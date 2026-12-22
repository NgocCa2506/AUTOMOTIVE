#include "Swc_IviGateway_Internal.h"
#include "Gw_Cfg.h"

namespace IviJson {

static void ver(JsonObject o, const char *key, const uint8 *v)
{
    if ((v[0] == 0xFFu) && (v[1] == 0xFFu) && (v[2] == 0xFFu)) { o[key] = nullptr; return; }
    char b[16];
    snprintf(b, sizeof b, "%u.%u.%u", v[0], v[1], v[2]);
    o[key] = b;
}

void ecus(JsonArray arr)
{
    for (uint8 n = 1u; n <= GW_NUM_ECUS; ++n) {
        Rte_EcuStatusType s;
        (void)Rte_Read_Com_EcuStatus(n, &s);
        JsonObject o = arr.createNestedObject();
        o["ecu"] = n;
        o["online"] = s.online == TRUE;
        ver(o, "version", s.ver);
        o["dtcConfirmed"] = s.dtcConfirmed;
        o["dtcActive"] = s.dtcActive == TRUE;
        o["sensorFaults"] = s.faults;
        o["alive"] = s.alive;
    }
}

void system(JsonObject o)
{
    Rte_PowerStateType p;
    Rte_SystemStatusType s;
    (void)Rte_Read_PowerManager_State(&p);
    (void)Rte_Read_Bsw_SystemStatus(&s);
    o["ecuPower"] = p.ecuPower == TRUE;
    o["powerOffPending"] = p.powerOffPending == TRUE;
    o["vehicleState"] = (p.vehicleState == RTE_VEHICLE_RUNNING) ? "RUNNING" : "STOPPED";
    o["timeSynced"] = s.timeSynced == TRUE;
    o["unixTime"] = s.unixTime;
    o["canOk"] = s.canOk == TRUE;
    o["canRx"] = s.canRxCount;
    o["canTxErrors"] = s.canTxErrors;
    o["timeAnswers"] = s.timeAnswers;
    o["timeSource"] = (s.timeSource == 2u) ? "ntp" : ((s.timeSource == 1u) ? "ivi" : "none");
}

void sensors(JsonObject obj)
{
    for (uint8 n = 1u; n <= GW_NUM_ECUS; ++n) {
        Rte_EcuStatusType st;
        (void)Rte_Read_Com_EcuStatus(n, &st);
        char key[2] = { char('0' + n), 0 };
        JsonObject o = obj.createNestedObject(key);
        o["online"] = st.online == TRUE;
        if (n == 2u) {
            Rte_PwrSensorType p;
            (void)Rte_Read_Com_PwrSensor(n, &p);
            JsonObject ina = o.createNestedObject("ina219");
            ina["valid"] = p.valid == TRUE;
            ina["busMv"] = p.busMv;
            ina["currentMa"] = p.currentMa;
            ina["powerMw"] = p.powerMw;
        } else {
            JsonArray bmp = o.createNestedArray("bmp280");
            for (uint8 i = 0u; i < 2u; ++i) {
                Rte_EnvSensorType e;
                (void)Rte_Read_Com_EnvSensor(n, i, &e);
                JsonObject b = bmp.createNestedObject();
                b["valid"] = e.valid == TRUE;
                b["tempC"] = e.tempC100 / 100.0;
                b["pressPa"] = e.pressPa;
            }
            if (st.ir == 0xFFu) { o["ir"] = nullptr; } else { o["ir"] = st.ir == 1u; }   /* true = obstacle */
        }
    }
}

void dtcs(JsonArray arr, const Rte_DtcType *e, int n)
{
    for (int i = 0; i < n; ++i) {
        JsonObject o = arr.createNestedObject();
        char txt[9], hex[7], ff[2 * DiagTester::DTC_FF_SIZE + 1];
        DiagTester::dtcToText(e[i].dtc, txt);
        snprintf(hex, sizeof hex, "%06lX", (unsigned long)e[i].dtc);
        o["dtc"] = hex;                                    /* IVI maps the code to a description */
        o["text"] = txt;
        o["status"] = e[i].status;
        o["testFailed"] = (e[i].status & 0x01u) != 0u;
        o["confirmed"] = (e[i].status & 0x08u) != 0u;
        o["occurrence"] = e[i].occurrence;
        if (e[i].firstTs == DiagTester::DTC_TS_UNKNOWN) { o["firstTime"] = nullptr; } else { o["firstTime"] = e[i].firstTs; }
        if (e[i].lastTs == DiagTester::DTC_TS_UNKNOWN)  { o["lastTime"] = nullptr; }  else { o["lastTime"] = e[i].lastTs; }
        if (e[i].ffValid) {
            for (int k = 0; k < DiagTester::DTC_FF_SIZE; ++k) { snprintf(&ff[2 * k], 3, "%02X", e[i].ff[k]); }
            o["freezeFrame"] = ff;
        } else {
            o["freezeFrame"] = nullptr;
        }
    }
}

void info(JsonObject o, const Rte_EcuInfoType &i)
{
    o["ok"] = i.ok;
    if (!i.ok) { return; }
    o["mode"] = (i.mode == 0u) ? "app" : "bootloader";
    ver(o, "appVersion", i.appVer);
    ver(o, "bootVersion", i.bootVer);
}

void ota(JsonObject d)
{
    Rte_OtaStateType s;
    (void)Rte_Read_OtaManager_State(&s);
    d["stage"] = s.stage;
    d["message"] = s.message;
    d["file"] = s.file;
    d["ecu"] = s.ecu;
    d["version"] = s.version;
    d["nrc"] = s.nrc;
    d["sent"] = s.sent;
    d["total"] = s.total;
    d["crc32"] = s.crc32;
    d["percent"] = s.percent;
    d["busy"] = s.busy == TRUE;
    d["success"] = s.success == TRUE;
}

void vehicle(JsonObject d)
{
    static const char *const pos[RTE_NUM_TIRES] = { "FL", "FR", "RL", "RR" };
    Rte_VehicleDataType v;
    Rte_PowerStateType p;
    (void)Rte_Read_VehicleData_State(&v);
    (void)Rte_Read_PowerManager_State(&p);
    JsonObject b = d.createNestedObject("battery");
    b["valid"] = v.battery.valid == TRUE;
    b["percent"] = v.battery.percent;
    b["mv"] = v.battery.mv;
    b["ma"] = v.battery.ma;
    b["charging"] = v.battery.charging == TRUE;
    JsonArray t = d.createNestedArray("tires");
    for (uint8 i = 0u; i < RTE_NUM_TIRES; ++i) {
        JsonObject o = t.createNestedObject();
        o["pos"] = pos[i];
        o["ecu"] = v.tire[i].ecu;
        o["idx"] = v.tire[i].idx;
        o["online"] = v.tire[i].online == TRUE;
        o["valid"] = v.tire[i].valid == TRUE;
        o["fault"] = v.tire[i].fault == TRUE;
        o["lowDtc"] = v.tire[i].lowPressure == TRUE;
        o["kPa"] = v.tire[i].pressPa / 1000.0;
        o["tempC"] = v.tire[i].tempC100 / 100.0;
    }
    JsonObject m = d.createNestedObject("mirrors");
    m["left"] = v.mirrorLeft == TRUE;
    m["right"] = v.mirrorRight == TRUE;
    d["vehicleState"] = (p.vehicleState == RTE_VEHICLE_RUNNING) ? "RUNNING" : "STOPPED";
    d["ecuPower"] = p.ecuPower == TRUE;
}

static void tsField(JsonObject o, const char *key, uint32 ts)
{
    if (ts == Notif::NOTIF_TS_NONE) { o[key] = nullptr; } else { o[key] = ts; }
}

void notifications(JsonObject d)
{
    static const char *const kind[] = { "none", "dtc", "battery", "ota", "ecu", "update" };
    static const char *const pos[4] = { "FL", "FR", "RL", "RR" };
    const Notif::Store &st = Rte_Read_Notification_Store();
    d["unread"] = st.unread();
    JsonArray arr = d.createNestedArray("items");
    for (uint8 i = 0u; i < st.count(); ++i) {
        const Notif::Item &it = st.at(i);
        JsonObject o = arr.createNestedObject();
        o["id"] = it.id;
        o["kind"] = kind[(it.kind <= 5u) ? it.kind : 0u];
        o["ecu"] = it.ecu;
        o["read"] = it.read != 0u;
        o["active"] = it.active != 0u;
        tsField(o, "time", it.time);
        if (it.kind == Notif::KIND_DTC) {
            char txt[9], hex[7], ff[2 * Notif::NOTIF_FF_SIZE + 1];
            DiagTester::dtcToText(it.dtc, txt);
            snprintf(hex, sizeof hex, "%06lX", (unsigned long)it.dtc);
            o["dtc"] = hex;
            o["text"] = txt;
            o["status"] = it.status;
            o["occurrence"] = it.occurrence;
            tsField(o, "firstTime", it.firstTs);
            tsField(o, "lastTime", it.lastTs);
            if (it.pos < 4u) { o["pos"] = pos[it.pos]; } else { o["pos"] = nullptr; }
            if (it.ffValid != 0u) {
                for (uint8 k = 0u; k < Notif::NOTIF_FF_SIZE; ++k) { snprintf(&ff[2 * k], 3, "%02X", it.ff[k]); }
                o["freezeFrame"] = ff;
            } else {
                o["freezeFrame"] = nullptr;
            }
        } else if (it.kind == Notif::KIND_BATTERY) {
            o["percent"] = it.value;
        } else if (it.kind == Notif::KIND_OTA) {
            char v[16];
            snprintf(v, sizeof v, "%u.%u.%u", it.ver[0], it.ver[1], it.ver[2]);
            static const char *const res[] = { "kept", "updated", "restored", "service" };
            o["success"] = it.value == 1u;
            o["result"] = res[(it.value <= 3u) ? it.value : 0u];      /* phase 9 */
            o["version"] = v;
            o["message"] = it.msg;
        } else if (it.kind == Notif::KIND_UPDATE) {                   /* phase 9 */
            static const char *const dec[] = { "pending", "accepted", "rejected" };
            static const char *const dl[] = { "none", "downloading", "ready", "error" };
            char v[16], r[16];
            snprintf(v, sizeof v, "%u.%u.%u", it.ver[0], it.ver[1], it.ver[2]);
            snprintf(r, sizeof r, "%u.%u.%u", it.ff[0], it.ff[1], it.ff[2]);
            o["version"] = v;
            o["running"] = r;
            o["decision"] = dec[(it.value <= 2u) ? it.value : 0u];
            o["download"] = dl[(it.status <= 3u) ? it.status : 0u];
            o["message"] = it.msg;
        } else {
            /* KIND_ECU: ecu + active are enough */
        }
    }
}

static void verField(JsonObject o, const char *key, const uint8 *v)
{
    if (v[0] == 0xFFu && v[1] == 0xFFu && v[2] == 0xFFu) { o[key] = nullptr; return; }
    char b[16]; snprintf(b, sizeof b, "%u.%u.%u", v[0], v[1], v[2]);
    o[key] = b;
}

void updates(JsonObject d)
{
    static const char *const dec[] = { "pending", "accepted", "rejected" };
    static const char *const dl[] = { "none", "downloading", "ready", "error" };
    Rte_UpdateStateType s;
    (void)Rte_Read_UpdateManager_State(&s);
    JsonArray a = d.createNestedArray("ecus");
    for (uint8 i = 0u; i < 3u; ++i) {
        const Rte_EcuUpdateType &e = s.ecu[i];
        JsonObject o = a.createNestedObject();
        o["ecu"] = i + 1u;
        o["offered"] = e.offered == TRUE;
        if (e.offered == TRUE) { verField(o, "version", e.ver); } else { o["version"] = nullptr; }
        verField(o, "running", e.running);
        o["decision"] = dec[(e.decision <= 2u) ? e.decision : 0u];
        o["download"] = dl[(e.dl <= 3u) ? e.dl : 0u];
        o["backup"] = e.backup == TRUE;
        if (e.backup == TRUE) { verField(o, "backupVersion", e.backupVer); } else { o["backupVersion"] = nullptr; }
        o["message"] = e.msg;
    }
    d["anyReady"] = s.anyReady == TRUE;
    d["lowBattery"] = s.blockedLowBattery == TRUE;
    d["busy"] = s.seqBusy == TRUE;
}

void powerSeq(JsonObject d)
{
    static const char *const act[] = { "none", "start", "off", "updateOff", "updateRestart" };
    static const char *const res[] = { "none", "updated", "kept", "restored", "service", "noBackup", "notReady" };
    Rte_UpdateStateType s;
    (void)Rte_Read_UpdateManager_State(&s);
    d["busy"] = s.seqBusy == TRUE;
    d["action"] = act[(s.seqAction <= 4u) ? s.seqAction : 0u];
    d["state"] = s.seqState;
    d["ecu"] = s.seqEcu;
    d["step"] = s.seqStep;
    d["percent"] = s.seqPercent;
    d["message"] = s.seqMsg;
    JsonArray r = d.createNestedArray("results");
    for (uint8 i = 0u; i < 3u; ++i) {
        JsonObject o = r.createNestedObject();
        o["ecu"] = i + 1u;
        o["result"] = res[(s.result[i] <= 6u) ? s.result[i] : 0u];
        verField(o, "version", s.resultVer[i]);
    }
}

} // namespace IviJson
