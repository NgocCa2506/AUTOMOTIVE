/**
 * @file    Swc_IviGateway_Http.cpp
 * @brief   REST API for the web dashboard / IVI (docs/GATEWAY_API.md section 1).
 */
#include "Swc_IviGateway_Internal.h"
#include "WebHost.h"

namespace {
WebServer *srv;

void cors()
{
    srv->sendHeader("Access-Control-Allow-Origin", "*");
    srv->sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    srv->sendHeader("Access-Control-Allow-Headers", "Content-Type");
}
void sendDoc(int code, DynamicJsonDocument &doc)
{
    String body;
    serializeJson(doc, body);
    cors();
    srv->send(code, "application/json", body);
}
void sendMsg(int code, bool ok, const String &msg)
{
    DynamicJsonDocument d(256);
    d["success"] = ok;
    d["message"] = msg;
    sendDoc(code, d);
}
uint8 ecuArg(DynamicJsonDocument *body = nullptr)
{
    long v = 0;
    if (srv->hasArg("ecu")) { v = srv->arg("ecu").toInt(); }
    else if ((body != nullptr) && (*body)["ecu"].is<int>()) { v = (*body)["ecu"].as<int>(); }
    return ((v >= 1) && (v <= 3)) ? (uint8)v : 0u;
}
bool otaBusy() { Rte_OtaStateType s; (void)Rte_Read_OtaManager_State(&s); return s.busy == TRUE; }

void otaUpdate()
{
    DynamicJsonDocument req(256);
    if (deserializeJson(req, srv->arg("plain")) || !req["file"].is<const char *>()) { sendMsg(400, false, "Invalid file request"); return; }
    if (otaBusy()) { sendMsg(409, false, "Update already running"); return; }
    char reason[64] = "";
    if (Rte_Call_OtaManager_Start(req["file"].as<const char *>(), ecuArg(&req), reason, sizeof(reason)) != E_OK) {
        String r(reason);
        sendMsg((r.startsWith("Vehicle") || r.startsWith("ECU power")) ? 403 : 400, false, r);
        return;
    }
    sendMsg(202, true, "Update started");
}
void otaStatus()  { DynamicJsonDocument d(768); IviJson::ota(d.to<JsonObject>()); sendDoc(200, d); }
void ecus()
{
    DynamicJsonDocument d(1024);
    IviJson::ecus(d.createNestedArray("ecus"));
    IviJson::system(d.createNestedObject("system"));
    sendDoc(200, d);
}
void sensors()    { DynamicJsonDocument d(1536); IviJson::sensors(d.to<JsonObject>()); sendDoc(200, d); }
void ecuInfo()
{
    uint8 ecu = ecuArg();
    if (ecu == 0u) { sendMsg(400, false, "ecu=1..3 required"); return; }
    if (otaBusy()) { sendMsg(409, false, "OTA running"); return; }
    Rte_EcuInfoType info;
    (void)Rte_Call_DiagManager_ReadInfo(ecu, &info);
    DynamicJsonDocument d(512);
    d["ecu"] = ecu;
    IviJson::info(d.createNestedObject("info"), info);
    sendDoc(info.ok ? 200 : 504, d);
}
void dtcRead()
{
    uint8 ecu = ecuArg();
    if (ecu == 0u) { sendMsg(400, false, "ecu=1..3 required"); return; }
    Rte_DtcType e[DiagTester::MAX_DTC];
    sint32 n = Rte_Call_DiagManager_ReadDtcs(ecu, e, DiagTester::MAX_DTC);
    if (n == RTE_E_BUSY) { sendMsg(409, false, "Diagnostic channel busy (OTA?)"); return; }
    if (n < 0) { sendMsg(504, false, "ECU does not answer"); return; }
    DynamicJsonDocument d(3072);
    d["success"] = true;
    d["ecu"] = ecu;
    IviJson::dtcs(d.createNestedArray("dtcs"), e, (int)n);
    sendDoc(200, d);
}
void dtcClear()
{
    DynamicJsonDocument req(128);
    (void)deserializeJson(req, srv->arg("plain"));
    uint8 ecu = ecuArg(&req);
    if (ecu == 0u) { sendMsg(400, false, "ecu=1..3 required"); return; }
    sint32 r = Rte_Call_DiagManager_ClearDtcs(ecu);
    if (r == RTE_E_BUSY) { sendMsg(409, false, "Diagnostic channel busy (OTA?)"); return; }
    if (r != 0) { sendMsg(502, false, r > 0 ? "ECU rejected (NRC 0x" + String((int)r, HEX) + ")" : String("ECU does not answer")); return; }
    Rte_Call_Notification_DtcCleared(ecu);
    sendMsg(200, true, "DTCs cleared");
}
void vehicle()    { DynamicJsonDocument d(1536); IviJson::vehicle(d.to<JsonObject>()); sendDoc(200, d); }
void updatesGet()
{
    DynamicJsonDocument d(3072);
    IviJson::updates(d.to<JsonObject>());
    JsonObject p = d.createNestedObject("powerSeq");
    IviJson::powerSeq(p);
    sendDoc(200, d);
}
void notificationsGet() { DynamicJsonDocument d(8192); IviJson::notifications(d.to<JsonObject>()); sendDoc(200, d); }
void settingsGet()
{
    cors();
    const char *js = IviSettings_Get();
    srv->send(200, "application/json", js[0] == '{' ? String(js) : String("null"));
}
void powerGet()   { DynamicJsonDocument d(512); IviJson::system(d.to<JsonObject>()); sendDoc(200, d); }
void powerSet()
{
    DynamicJsonDocument req(128);
    if (deserializeJson(req, srv->arg("plain")) || !req["on"].is<bool>()) { sendMsg(400, false, "{\"on\":true|false}"); return; }
    Rte_Call_PowerManager_SetEcuPower(req["on"].as<bool>() ? TRUE : FALSE);
    powerGet();
}
void vehicleState()
{
    DynamicJsonDocument req(128);
    if (deserializeJson(req, srv->arg("plain")) || !req["state"].is<const char *>()) {
        sendMsg(400, false, "{\"state\":\"RUNNING\"|\"STOPPED\"}"); return;
    }
    String st = req["state"].as<String>();
    if ((st != "RUNNING") && (st != "STOPPED")) { sendMsg(400, false, "state must be RUNNING or STOPPED"); return; }
    Rte_Call_PowerManager_SetVehicleState(st == "RUNNING" ? RTE_VEHICLE_RUNNING : RTE_VEHICLE_STOPPED);
    powerGet();
}
} // namespace

void IviHttp_Init(void)
{
    srv = WebHost_GetServer();
    static const char *const postRoutes[] = { "/api/stm32/update", "/api/dtc/clear", "/api/power", "/api/vehicle-state" };
    for (const char *r : postRoutes) { srv->on(r, HTTP_OPTIONS, []() { cors(); srv->send(204); }); }
    srv->on("/api/stm32/update", HTTP_POST, otaUpdate);
    srv->on("/api/stm32/status", HTTP_GET, otaStatus);
    srv->on("/api/ecus", HTTP_GET, ecus);
    srv->on("/api/sensors", HTTP_GET, sensors);
    srv->on("/api/vehicle", HTTP_GET, vehicle);
    srv->on("/api/settings", HTTP_GET, settingsGet);
    srv->on("/api/notifications", HTTP_GET, notificationsGet);
    srv->on("/api/updates", HTTP_GET, updatesGet);                 /* phase 9 */
    srv->on("/api/ecu/info", HTTP_GET, ecuInfo);
    srv->on("/api/dtc", HTTP_GET, dtcRead);
    srv->on("/api/dtc/clear", HTTP_POST, dtcClear);
    srv->on("/api/power", HTTP_GET, powerGet);
    srv->on("/api/power", HTTP_POST, powerSet);
    srv->on("/api/vehicle-state", HTTP_POST, vehicleState);
}
