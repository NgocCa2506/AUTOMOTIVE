/**
 * @file    Swc_IviGateway_Serial.cpp
 * @brief   JSON lines on the USB serial port (CP2102) for APP_QT, protocol v2 (phase 7),
 *          ESP32/docs/GATEWAY_API.md section 2.
 *
 *  ESP32 -> Qt
 *    {"lock","light","warn","ip"}                     state (kept from v1, also "type":"state")
 *    {"type":"hello","proto":2}                       once after boot (Qt re-syncs)
 *    {"type":"settings","data":{...}|null}            answer to sync (null: nothing stored yet)
 *    {"type":"vehicle", battery, tires, mirrors ...}  every GW_IVI_VEHICLE_PERIOD_MS
 *    {"type":"ecus"} / {"type":"sensors"}             every GW_IVI_ECUS_PERIOD_MS
 *    {"type":"ota"} ... {"type":"dtc"} {"type":"info"} {"type":"result"}
 *    {"type":"notifications","unread",items[]}        answer to sync + at every change (phase 8)
 *  Qt -> ESP32
 *    sync, setLock, setLight, setWarning, setSettings, readDtc, clearDtc, getInfo,
 *    setPower, setVehicleState, startOta,
 *    setTime {"unix"}, notifRead {"id"}, notifReadAll, notifDelete {"id"}   (phase 8)
 *    updateDecision {"ecu","accept"}, updateRetry {"ecu"},
 *    powerAction {"action":"start|off|updateOff|updateRestart"}             (phase 9)
 *  ESP32 -> Qt (phase 9): {"type":"updates"}, {"type":"powerSeq"} at every change, 0.3 s during a sequence
 *
 *  One JSON line = one Serial.write(): log lines of other tasks cannot split it.
 *  The link works from the first loop() after boot (Wi-Fi no longer blocks start-up).
 */
#include "Swc_IviGateway_Internal.h"
#include "Gw_Cfg.h"
#include <Preferences.h>
#include <WiFi.h>

namespace {
Preferences prefs;
bool lockState, lightState, warnState;
String rx;
bool rxOverflow = false;
uint32 lastVehicle = 0u, lastEcus = 0u, lastOta = 0u, lastIpCheck = 0u;
bool otaWasBusy = false;
bool helloSent = false;
uint32 sentNotifRevision = 0xFFFFFFFFu;
uint32 sentUpdRevision = 0xFFFFFFFFu;     /* phase 9 */
uint32 lastUpdPush = 0u;
String lastIp;

void sendLine(DynamicJsonDocument &d)
{
    String s;
    serializeJson(d, s);
    s += '\n';
    Serial.write(reinterpret_cast<const uint8_t *>(s.c_str()), s.length());
}

String currentIp() { return WiFi.isConnected() ? WiFi.localIP().toString() : String(""); }

void sendState()
{
    DynamicJsonDocument d(256);
    d["type"] = "state";
    d["lock"] = lockState;
    d["light"] = lightState;
    d["warn"] = warnState;
    d["ip"] = currentIp();
    sendLine(d);
}

void sendSettings()
{
    const char *js = IviSettings_Get();
    DynamicJsonDocument d(GW_SETTINGS_MAX_LEN * 2u + 256u);
    d["type"] = "settings";
    DynamicJsonDocument data(GW_SETTINGS_MAX_LEN * 2u);
    if ((js[0] == '{') && !deserializeJson(data, js) && data.is<JsonObject>()) { d["data"] = data.as<JsonObject>(); }
    else { d["data"] = nullptr; }
    sendLine(d);
}

void sendResult(const char *cmd, bool ok, const String &msg)
{
    DynamicJsonDocument d(256);
    d["type"] = "result";
    d["cmd"] = cmd;
    d["success"] = ok;
    d["message"] = msg;
    sendLine(d);
}

void pushVehicle()
{
    DynamicJsonDocument d(1536);
    d["type"] = "vehicle";
    IviJson::vehicle(d.as<JsonObject>());
    sendLine(d);
}

void pushEcus()
{
    DynamicJsonDocument a(1024);
    a["type"] = "ecus";
    IviJson::ecus(a.createNestedArray("ecus"));
    IviJson::system(a.createNestedObject("system"));
    sendLine(a);
    DynamicJsonDocument b(1536);
    b["type"] = "sensors";
    IviJson::sensors(b.createNestedObject("sensors"));
    sendLine(b);
}

void pushOta()
{
    DynamicJsonDocument d(768);
    d["type"] = "ota";
    IviJson::ota(d.createNestedObject("ota"));
    sendLine(d);
}

void pushUpdates()                         /* phase 9: offers + lock-menu sequence */
{
    Rte_UpdateStateType s;
    (void)Rte_Read_UpdateManager_State(&s);
    DynamicJsonDocument a(2048);
    a["type"] = "updates";
    IviJson::updates(a.as<JsonObject>());
    sendLine(a);
    DynamicJsonDocument b(1024);
    b["type"] = "powerSeq";
    IviJson::powerSeq(b.as<JsonObject>());
    sendLine(b);
    sentUpdRevision = s.revision;
    lastUpdPush = millis();
}

void pushNotifications()
{
    DynamicJsonDocument d(8192);
    d["type"] = "notifications";
    IviJson::notifications(d.as<JsonObject>());
    sendLine(d);
    sentNotifRevision = Rte_Read_Notification_Store().revision();
}

void handle(const String &line)
{
    DynamicJsonDocument in(GW_SETTINGS_MAX_LEN * 2u + 512u);
    if (deserializeJson(in, line) || !in["cmd"].is<const char *>()) { return; }
    String cmd = in["cmd"].as<String>();
    int ecu = in["ecu"] | 0;

    if (cmd == "sync") { sendState(); sendSettings(); pushVehicle(); pushEcus(); pushNotifications(); pushUpdates(); return; }
    if (cmd == "updateDecision") {                                   /* phase 9 */
        bool ok = Rte_Call_UpdateManager_Decision((uint8)ecu, (in["accept"] | false) ? TRUE : FALSE) == E_OK;
        sendResult("updateDecision", ok, ok ? String("ok") : String("no offer for this ECU / busy"));
        pushUpdates();
        return;
    }
    if (cmd == "updateRetry") {
        bool ok = Rte_Call_UpdateManager_Retry((uint8)ecu) == E_OK;
        sendResult("updateRetry", ok, ok ? String("downloading again") : String("nothing to retry"));
        return;
    }
    if (cmd == "powerAction") {
        static const char *const names[] = { "", "start", "off", "updateOff", "updateRestart" };
        String a = in["action"] | "";
        Rte_PowerActionType pa = RTE_PA_NONE;
        for (uint8 k = 1u; k <= 4u; ++k) if (a == names[k]) pa = (Rte_PowerActionType)k;
        char reason[64] = "";
        bool ok = (pa != RTE_PA_NONE) && Rte_Call_UpdateManager_PowerAction(pa, reason, sizeof(reason)) == E_OK;
        sendResult("powerAction", ok, ok ? a : String(pa == RTE_PA_NONE ? "unknown action" : reason));
        pushUpdates();
        return;
    }
    if (cmd == "setTime") {
        uint32 t = in["unix"] | 0u;
        Rte_Call_StbM_SetIviTime(t);                 /* used when the gateway has no NTP (no Wi-Fi) */
        return;
    }
    if (cmd == "notifRead")    { (void)Rte_Call_Notification_MarkRead((uint16)(in["id"] | 0)); pushNotifications(); return; }
    if (cmd == "notifReadAll") { (void)Rte_Call_Notification_MarkAllRead(); pushNotifications(); return; }
    if (cmd == "notifDelete")  { (void)Rte_Call_Notification_Remove((uint16)(in["id"] | 0)); pushNotifications(); return; }
    if ((cmd == "setLock") || (cmd == "setLight") || (cmd == "setWarning")) {
        bool v = in["value"] | false;
        if (cmd == "setLock")       { lockState = v;  prefs.putBool("lock", v); }
        else if (cmd == "setLight") { lightState = v; prefs.putBool("light", v); }
        else                        { warnState = v;  prefs.putBool("warn", v); }
        sendState();
        return;
    }
    if (cmd == "setSettings") {
        if (!in["data"].is<JsonObject>()) { sendResult("setSettings", false, "data must be an object"); return; }
        String js;
        serializeJson(in["data"], js);
        bool ok = IviSettings_Set(js.c_str());
        sendResult("setSettings", ok, ok ? String("saved") : String("settings too large"));
        return;
    }
    if (cmd == "setPower") {
        Rte_Call_PowerManager_SetEcuPower((in["value"] | true) ? TRUE : FALSE);
        Rte_PowerStateType p;
        (void)Rte_Read_PowerManager_State(&p);
        sendResult("setPower", true, p.powerOffPending == TRUE ? "deferred until OTA ends" : "ok");
        return;
    }
    if (cmd == "setVehicleState") {
        String v = in["value"] | "";
        if ((v != "RUNNING") && (v != "STOPPED")) { sendResult("setVehicleState", false, "RUNNING or STOPPED"); return; }
        Rte_Call_PowerManager_SetVehicleState(v == "RUNNING" ? RTE_VEHICLE_RUNNING : RTE_VEHICLE_STOPPED);
        sendResult("setVehicleState", true, v);
        return;
    }
    if (cmd == "startOta") {
        char reason[64] = "";
        bool ok = Rte_Call_OtaManager_Start(in["file"] | "", (uint8)((ecu >= 1 && ecu <= 3) ? ecu : 0),
                                            reason, sizeof(reason)) == E_OK;
        sendResult("startOta", ok, ok ? String("started") : String(reason));
        return;
    }
    if ((ecu < 1) || (ecu > 3)) { sendResult(cmd.c_str(), false, "ecu=1..3 required"); return; }

    if (cmd == "readDtc") {
        Rte_DtcType e[DiagTester::MAX_DTC];
        sint32 n = Rte_Call_DiagManager_ReadDtcs((uint8)ecu, e, DiagTester::MAX_DTC);
        if (n < 0) { sendResult("readDtc", false, n == RTE_E_BUSY ? "busy (OTA?)" : "ECU does not answer"); return; }
        DynamicJsonDocument d(3072);
        d["type"] = "dtc";
        d["ecu"] = ecu;
        IviJson::dtcs(d.createNestedArray("dtcs"), e, (int)n);
        sendLine(d);
    } else if (cmd == "clearDtc") {
        sint32 r = Rte_Call_DiagManager_ClearDtcs((uint8)ecu);
        if (r == 0) { Rte_Call_Notification_DtcCleared((uint8)ecu); }
        DynamicJsonDocument d(256);
        d["type"] = "result";
        d["cmd"] = "clearDtc";
        d["ecu"] = ecu;
        d["success"] = (r == 0);
        d["message"] = (r == 0) ? "cleared" : (r == RTE_E_BUSY ? "busy (OTA?)" : "failed");
        sendLine(d);
        if (r == 0) { pushNotifications(); }
    } else if (cmd == "getInfo") {
        Rte_EcuInfoType info;
        (void)Rte_Call_DiagManager_ReadInfo((uint8)ecu, &info);
        DynamicJsonDocument d(384);
        d["type"] = "info";
        d["ecu"] = ecu;
        IviJson::info(d.createNestedObject("info"), info);
        sendLine(d);
    } else {
        /* unknown command: ignored */
    }
}
} // namespace

void IviSerial_Init(void)
{
    prefs.begin("qtlink", false);
    lockState = prefs.getBool("lock", false);
    lightState = prefs.getBool("light", false);
    warnState = prefs.getBool("warn", false);
    rx.reserve(GW_IVI_RX_LINE_MAX + 8u);
    IviSettings_Init();
}

void IviSerial_MainFunction(void)
{
    while (Serial.available()) {
        char c = char(Serial.read());
        if (c == '\n') {
            if (!rxOverflow) { rx.trim(); if (rx.length()) { handle(rx); } }
            rx = "";
            rxOverflow = false;
        } else if (rx.length() < GW_IVI_RX_LINE_MAX) {
            rx += c;
        } else {
            rxOverflow = true;                       /* drop the rest of this line */
        }
    }
    uint32 now = millis();
    if (!helloSent) {                                /* boot announcement: Qt may have missed the sync */
        helloSent = true;
        DynamicJsonDocument h(64);
        h["type"] = "hello";
        h["proto"] = 2;
        sendLine(h);
        sendState();
    }
    if (now - lastIpCheck >= 1000u) {               /* Wi-Fi comes later: tell Qt the IP */
        lastIpCheck = now;
        String ip = currentIp();
        if (ip != lastIp) { lastIp = ip; sendState(); }
    }
    if (now - lastVehicle >= GW_IVI_VEHICLE_PERIOD_MS) { lastVehicle = now; pushVehicle(); }
    if (now - lastEcus >= GW_IVI_ECUS_PERIOD_MS) { lastEcus = now; pushEcus(); }
    Rte_OtaStateType s;
    (void)Rte_Read_OtaManager_State(&s);
    bool busy = s.busy == TRUE;
    if ((busy && (now - lastOta >= 500u)) || (busy != otaWasBusy)) { lastOta = now; pushOta(); }
    otaWasBusy = busy;
    if (Rte_Read_Notification_Store().revision() != sentNotifRevision) { pushNotifications(); }
    {
        Rte_UpdateStateType us;
        (void)Rte_Read_UpdateManager_State(&us);
        uint32 period = (us.seqBusy == TRUE) ? 300u : 2000u;    /* progress bar during the sequence */
        if (us.revision != sentUpdRevision || (now - lastUpdPush) >= period) { pushUpdates(); }
    }
    IviSettings_MainFunction();
}
