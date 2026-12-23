/**
 * @file    Swc_UpdateManager.cpp
 * @brief   see Swc_UpdateManager.h. Policy (retries, trial, rollback) is in Update_Logic (tested on the
 *          PC and against the real STM32 bootloader); this file binds it to SPIFFS, Supabase, the relay.
 */
#include "Swc_UpdateManager.h"
#include "Rte.h"
#include "Gw_Cfg.h"
#include "Update_Logic.h"
#include "DiagTester_Backup.h"
#include "Notification_Logic.h"
#include <Arduino.h>
#include <string.h>

namespace {

/* ---------------------------------------------------------------- state */
struct EcuCtx {
    bool    offered;
    uint8   ver[3];
    char    url[200];
    uint8   decision;
    uint8   dl;
    bool    rejected;           /* RAM only: offered again after the next start */
    bool    backup;
    uint8   backupVer[3];
    uint32  backupRetryAt;
    char    msg[48];
};

struct Persist {                /* NVS blob "upd" */
    uint8 magic;                /* 'U' */
    uint8 version;              /* 1   */
    uint8 accMask;              /* bit n: version accepted for ECU n+1 */
    uint8 acc[3][3];
    uint8 inProgMask;           /* bit n: update of ECU n+1 interrupted / needs service */
    uint8 startAfterBoot;       /* "Cập nhật và khởi động lại" -> RUNNING after the restart */
};

portMUX_TYPE        um_lock = portMUX_INITIALIZER_UNLOCKED;
EcuCtx              um_ecu[3];
Persist             um_nv;
Rte_UpdateStateType um_pub;           /* published copy (IVI)  */
volatile Rte_PowerActionType um_req = RTE_PA_NONE;
volatile bool       um_probe = false; /* recovery probe requested */
uint32              um_probeAt = 0;
uint32              um_lastCatalog = 0;
bool                um_catalogFetched = false;

const char *updPath(uint8 e) { static char p[3][20]; snprintf(p[e - 1], 20, "/upd_mcu%u.bin", e); return p[e - 1]; }
const char *bkPath(uint8 e)  { static char p[3][20]; snprintf(p[e - 1], 20, "/bk_mcu%u.bin", e);  return p[e - 1]; }

void savePersist() { (void)Rte_Call_UpdStore_Save(reinterpret_cast<const uint8 *>(&um_nv), sizeof(um_nv)); }

void publish()
{
    Rte_EcuUpdateType eu[3];
    for (uint8 i = 0; i < 3; ++i) {
        const EcuCtx &c = um_ecu[i];
        Rte_EcuUpdateType &o = eu[i];
        Rte_EcuStatusType st;
        (void)Rte_Read_Com_EcuStatus(uint8(i + 1), &st);
        o.offered = c.offered ? TRUE : FALSE;
        memcpy(o.ver, c.ver, 3);
        memcpy(o.running, st.ver, 3);
        o.decision = c.decision;
        o.dl = c.dl;
        o.backup = c.backup ? TRUE : FALSE;
        memcpy(o.backupVer, c.backupVer, 3);
        memcpy(o.msg, c.msg, sizeof(o.msg));
    }
    boolean ready = FALSE;
    for (uint8 i = 0; i < 3; ++i)
        if (um_ecu[i].offered && um_ecu[i].decision == Notif::DEC_ACCEPTED && um_ecu[i].dl == Notif::DL_READY && um_ecu[i].backup)
            ready = TRUE;
    Rte_VehicleDataType v;
    (void)Rte_Read_VehicleData_State(&v);
    /* TAM THOI: bo qua dieu kien pin (valid + >= GW_UPD_MIN_BATTERY)
    boolean low = (v.battery.valid == FALSE || v.battery.percent < GW_UPD_MIN_BATTERY) ? TRUE : FALSE;
    */
    boolean low = FALSE;
    portENTER_CRITICAL(&um_lock);                    /* only the fields owned here (seq* by seqSet) */
    if (memcmp(eu, um_pub.ecu, sizeof(eu)) != 0 || ready != um_pub.anyReady || low != um_pub.blockedLowBattery) {
        memcpy(um_pub.ecu, eu, sizeof(eu));
        um_pub.anyReady = ready;
        um_pub.blockedLowBattery = low;
        ++um_pub.revision;
    }
    portEXIT_CRITICAL(&um_lock);
}

void seqSet(const char *state, uint8 ecu, const char *step, uint8 pct, const char *msg)
{
    portENTER_CRITICAL(&um_lock);
    if (state) strlcpy(um_pub.seqState, state, sizeof(um_pub.seqState));
    um_pub.seqEcu = ecu;
    if (step) strlcpy(um_pub.seqStep, step, sizeof(um_pub.seqStep));
    um_pub.seqPercent = pct;
    if (msg) strlcpy(um_pub.seqMsg, msg, sizeof(um_pub.seqMsg));
    ++um_pub.revision;
    portEXIT_CRITICAL(&um_lock);
}

void postOffer(uint8 e)
{
    EcuCtx &c = um_ecu[e - 1];
    Rte_EcuStatusType st;
    (void)Rte_Read_Com_EcuStatus(e, &st);
    Rte_Call_Notification_PostUpdate(e, c.ver, st.ver, c.decision, c.dl, c.msg);
}

void yieldFn() { vTaskDelay(1); }

bool verify(uint8 e, Upd::Slot s, DiagTester::OtaHeader &h)
{
    const char *p = (s == Upd::SLOT_UPDATE) ? updPath(e) : bkPath(e);
    if (Rte_Call_FirmwareStore_Exists(p) == FALSE) return false;
    DiagTester::IOtaSource *src = Rte_Call_FirmwareStore_Open(p);
    if (src == nullptr) return false;
    bool ok = DiagTester::otaImageCheck(*src, h, yieldFn) == DiagTester::OTA_IMG_OK && h.ecuId == e;
    Rte_Call_FirmwareStore_Close();
    return ok;
}

/* ---------------------------------------------------------------- power-cycle for the bootloader window */
struct RelayPower : DiagTester::IPowerControl {
    bool powerCycle() override {
        Rte_Call_IoHwAb_SetEcuPower(FALSE);
        vTaskDelay(pdMS_TO_TICKS(GW_UPD_POWER_OFF_MS));
        Rte_Call_IoHwAb_SetEcuPower(TRUE);
        return true;
    }
};
RelayPower um_power;

/* ---------------------------------------------------------------- Update_Logic environment */
class EspEnv : public Upd::IEnv, public DiagTester::IOtaProgress {
public:
    uint8 curEcu = 0;
    bool verifyFile(uint8_t e, Upd::Slot s, DiagTester::OtaHeader &h) override { return verify(e, s, h); }
    bool refetchUpdate(uint8_t e) override {
        EcuCtx &c = um_ecu[e - 1];
        return c.url[0] != 0 && Rte_Call_Catalog_Download(c.url, updPath(e)) == TRUE;
    }
    DiagTester::OtaResult flash(uint8_t e, Upd::Slot s) override {
        DiagTester::OtaResult r = { false, DiagTester::OTA_ST_CHECKING, 0, "Cannot open the file" };
        DiagTester::OtaHeader h;
        if (!verify(e, s, h)) return r;
        DiagTester::IOtaSource *src = Rte_Call_FirmwareStore_Open(s == Upd::SLOT_UPDATE ? updPath(e) : bkPath(e));
        if (src == nullptr) return r;
        curEcu = e;
        DiagTester::IDiagLink &link = Rte_Call_DiagTester_GetLink();
        DiagTester::Uds uds(link);
        DiagTester::OtaFlasher fl(uds, link);
        fl.setPowerControl(&um_power);
        r = fl.run(*src, h, *this);
        Rte_Call_FirmwareStore_Close();
        return r;
    }
    bool trial(uint8_t e, const uint8_t ver[3], uint32_t ms) override {
        seqSet(nullptr, e, "trial", 96, "Chạy thử phiên bản mới");
        uint32 start = millis(), lastOnline = 0;
        bool seen = false;
        while (millis() - start < ms) {
            Rte_EcuStatusType st;
            (void)Rte_Read_Com_EcuStatus(e, &st);
            if (st.online == TRUE && memcmp(st.ver, ver, 3) == 0) {
                if (!seen) { seen = true; }
                lastOnline = millis();
            } else if (seen && millis() - lastOnline > 1000u) {
                return false;                         /* resets / stops sending after it started */
            }
            vTaskDelay(pdMS_TO_TICKS(100));
        }
        return seen && millis() - lastOnline <= 1000u;
    }
    void promoteUpdate(uint8_t e) override {
        DiagTester::OtaHeader h;
        if (verify(e, Upd::SLOT_UPDATE, h) && Rte_Call_FirmwareStore_Rename(updPath(e), bkPath(e)) == TRUE) {
            EcuCtx &c = um_ecu[e - 1];
            c.backup = true;
            c.backupVer[0] = h.verMajor; c.backupVer[1] = h.verMinor; c.backupVer[2] = h.verPatch;
        }
    }
    void setInProgress(uint8_t e, bool on) override {
        uint8 b = uint8(1u << (e - 1));
        uint8 m = on ? uint8(um_nv.inProgMask | b) : uint8(um_nv.inProgMask & ~b);
        if (m != um_nv.inProgMask) { um_nv.inProgMask = m; savePersist(); }
    }
    void onStep(uint8_t e, const char *step) override {
        seqSet(nullptr, e, step, um_pub.seqPercent, strcmp(step, "restoring") == 0 ? "Khôi phục phiên bản cũ" :
                                                     strcmp(step, "retrying") == 0 ? "Thử lại" : "Chạy thử");
    }
    /* IOtaProgress */
    void onStage(DiagTester::OtaStage s, const char *m) override { seqSet(nullptr, curEcu, DiagTester::otaStageName(s), um_pub.seqPercent, m); }
    void onBytes(uint32_t sent, uint32_t total) override {
        seqSet(nullptr, curEcu, "writing", uint8((uint64_t(sent) * 95u) / (total ? total : 1u)), "Đang nạp firmware");
    }
};
EspEnv um_env;

/* ---------------------------------------------------------------- jobs of the task */
void refreshBackupFlags()
{
    for (uint8 e = 1; e <= 3; ++e) {
        DiagTester::OtaHeader h;
        EcuCtx &c = um_ecu[e - 1];
        c.backup = verify(e, Upd::SLOT_BACKUP, h);
        if (c.backup) { c.backupVer[0] = h.verMajor; c.backupVer[1] = h.verMinor; c.backupVer[2] = h.verPatch; }
    }
}

void backupJob()
{
    for (uint8 e = 1; e <= 3; ++e) {
        EcuCtx &c = um_ecu[e - 1];
        Rte_EcuStatusType st;
        (void)Rte_Read_Com_EcuStatus(e, &st);
        if (st.online == FALSE || Upd::versionUnknown(st.ver)) continue;
        if (c.backup && memcmp(c.backupVer, st.ver, 3) == 0) continue;
        if ((sint32)(millis() - c.backupRetryAt) < 0) continue;
        if (Rte_Call_DiagTester_Lock(0u) == FALSE) return;             /* OTA / DTC read running */
        bool ok = false;
        DiagTester::IBackupSink *sink = Rte_Call_FirmwareStore_BeginWrite(bkPath(e));
        if (sink != nullptr) {
            DiagTester::Uds uds(Rte_Call_DiagTester_GetLink());
            DiagTester::OtaHeader h;
            DiagTester::BackupError be = DiagTester::readFirmware(uds, e, *sink, h);
            ok = (be == DiagTester::BACKUP_OK);
            (void)Rte_Call_FirmwareStore_EndWrite(ok ? TRUE : FALSE);
            Serial.printf("[UpdateManager] backup MCU%u (0x23): %s\n", e, DiagTester::backupErrorText(be));
        }
        Rte_Call_DiagTester_Unlock();
        DiagTester::OtaHeader h;
        if (ok) ok = verify(e, Upd::SLOT_BACKUP, h) && h.verMajor == st.ver[0] && h.verMinor == st.ver[1] && h.verPatch == st.ver[2];
        if (!ok) {                                   /* fallback: same version from Supabase */
            char url[200];
            if (Rte_Call_Catalog_Find(e, st.ver, url, sizeof(url)) == TRUE && Rte_Call_Catalog_Download(url, bkPath(e)) == TRUE)
                ok = verify(e, Upd::SLOT_BACKUP, h) && h.verMajor == st.ver[0] && h.verMinor == st.ver[1] && h.verPatch == st.ver[2];
        }
        c.backup = ok;
        if (ok) memcpy(c.backupVer, st.ver, 3);
        else { (void)Rte_Call_FirmwareStore_Remove(bkPath(e)); c.backupRetryAt = millis() + GW_UPD_BACKUP_RETRY_MS; }
        return;                                       /* one ECU per pass */
    }
}

void offerJob()
{
    for (uint8 e = 1; e <= 3; ++e) {
        EcuCtx &c = um_ecu[e - 1];
        Rte_EcuStatusType st;
        (void)Rte_Read_Com_EcuStatus(e, &st);
        if (st.online == FALSE || Upd::versionUnknown(st.ver)) continue;
        uint8 lv[3]; char url[200];
        bool has = Rte_Call_Catalog_Latest(e, lv, url, sizeof(url)) == TRUE && Upd::compareVersion(lv, st.ver) > 0;
        if (has && (!c.offered || memcmp(c.ver, lv, 3) != 0)) {
            c.offered = true;
            memcpy(c.ver, lv, 3);
            strlcpy(c.url, url, sizeof(c.url));
            c.rejected = false;
            c.msg[0] = 0;
            bool acc = (um_nv.accMask & (1u << (e - 1))) && memcmp(um_nv.acc[e - 1], lv, 3) == 0;
            c.decision = acc ? Notif::DEC_ACCEPTED : Notif::DEC_PENDING;
            DiagTester::OtaHeader h;
            c.dl = (acc && verify(e, Upd::SLOT_UPDATE, h) && h.verMajor == lv[0] && h.verMinor == lv[1] && h.verPatch == lv[2])
                   ? Notif::DL_READY : Notif::DL_NONE;
            postOffer(e);
        } else if (!has && c.offered) {
            c.offered = false;                        /* installed (or withdrawn) */
            um_nv.accMask = uint8(um_nv.accMask & ~(1u << (e - 1)));
            savePersist();
            (void)Rte_Call_FirmwareStore_Remove(updPath(e));
            Rte_Call_Notification_PostRemoveUpdate(e);
        }
    }
}

void downloadJob()
{
    for (uint8 e = 1; e <= 3; ++e) {
        EcuCtx &c = um_ecu[e - 1];
        if (!c.offered || c.decision != Notif::DEC_ACCEPTED || c.dl != Notif::DL_NONE) continue;
        c.dl = Notif::DL_DOWNLOADING; c.msg[0] = 0; postOffer(e); publish();
        DiagTester::OtaHeader h;
        bool ok = Rte_Call_Catalog_Download(c.url, updPath(e)) == TRUE && verify(e, Upd::SLOT_UPDATE, h) &&
                  h.verMajor == c.ver[0] && h.verMinor == c.ver[1] && h.verPatch == c.ver[2];
        if (!ok) (void)Rte_Call_FirmwareStore_Remove(updPath(e));
        c.dl = ok ? Notif::DL_READY : Notif::DL_ERROR;
        strlcpy(c.msg, ok ? "" : "Tải hoặc kiểm tra file thất bại", sizeof(c.msg));
        postOffer(e);
        return;
    }
}

void recoveryProbe()
{
    for (uint8 e = 1; e <= 3; ++e) {
        Rte_EcuStatusType st;
        (void)Rte_Read_Com_EcuStatus(e, &st);
        bool flagged = (um_nv.inProgMask & (1u << (e - 1))) != 0u;
        if (st.online == TRUE && !flagged) continue;
        if (Rte_Call_DiagTester_Lock(5000u) == FALSE) return;
        DiagTester::Uds uds(Rte_Call_DiagTester_GetLink());
        uds.setEcu(e);
        uint8 r[16]; static const uint8 q[] = { 0x22, 0xF1, 0xA0 };
        int n = uds.request(q, sizeof(q), r, sizeof(r));
        bool inBoot = (n >= 5 && r[0] == 0x62 && r[4] == 1u);
        bool inApp  = (n >= 5 && r[0] == 0x62 && r[4] == 0u);
        if (inBoot) {
            seqSet("running", e, "restoring", 0, "Khôi phục ECU sau lần cập nhật lỗi");
            Upd::Policy p = { GW_UPD_RETRIES, GW_UPD_TRIAL_MS };
            Upd::Outcome o = Upd::recoverEcu(um_env, e, p);
            Rte_Call_Notification_PostOtaResult(e, o.result == Upd::R_RESTORED ? Notif::OTA_RESTORED : Notif::OTA_SERVICE, o.ver,
                                                o.result == Upd::R_RESTORED ? "Đã khôi phục khi khởi động" : "Cần bảo dưỡng");
            seqSet("idle", 0, "", 0, "");
        } else if (inApp && flagged) {
            um_env.setInProgress(e, false);
        }
        Rte_Call_DiagTester_Unlock();
    }
}

void runSequence(Rte_PowerActionType a)
{
    portENTER_CRITICAL(&um_lock);
    um_pub.seqBusy = TRUE; um_pub.seqAction = (uint8)a;
    memset(um_pub.result, 0, sizeof(um_pub.result));
    portEXIT_CRITICAL(&um_lock);
    seqSet("running", 0, "prepare", 0, "Chuẩn bị cập nhật");
    Rte_Call_PowerManager_SetVehicleState(RTE_VEHICLE_STOPPED);
    Rte_Call_IoHwAb_SetEcuPower(TRUE);

    bool sel[4] = { false, false, false, false };
    for (uint8 e = 1; e <= 3; ++e) {
        const EcuCtx &c = um_ecu[e - 1];
        sel[e] = c.offered && c.decision == Notif::DEC_ACCEPTED && c.dl == Notif::DL_READY && c.backup;
    }
    uint8 order[3];
    uint8 n = Upd::updateOrder(sel, order);
    if (Rte_Call_DiagTester_Lock(10000u) == FALSE) n = 0;
    Upd::Policy pol = { GW_UPD_RETRIES, GW_UPD_TRIAL_MS };
    for (uint8 i = 0; i < n; ++i) {
        uint8 e = order[i];
        seqSet(nullptr, e, "start", 0, "Bắt đầu");
        Upd::Outcome o = Upd::updateEcu(um_env, e, pol);
        static const uint8 code[] = { Notif::OTA_FAILED_KEPT, Notif::OTA_UPDATED, Notif::OTA_FAILED_KEPT, Notif::OTA_RESTORED,
                                      Notif::OTA_SERVICE, Notif::OTA_FAILED_KEPT, Notif::OTA_FAILED_KEPT };
        Rte_Call_Notification_PostOtaResult(e, code[o.result], o.result == Upd::R_UPDATED ? o.ver : um_ecu[e - 1].ver, o.msg);
        portENTER_CRITICAL(&um_lock);
        um_pub.result[e - 1] = (uint8)o.result;
        memcpy(um_pub.resultVer[e - 1], o.ver, 3);
        portEXIT_CRITICAL(&um_lock);
        if (o.result == Upd::R_UPDATED) {
            um_ecu[e - 1].offered = false;
            um_nv.accMask = uint8(um_nv.accMask & ~(1u << (e - 1)));
            savePersist();
            Rte_Call_Notification_PostRemoveUpdate(e);
        }
        Serial.printf("[UpdateManager] MCU%u: %s\n", e, o.msg);
    }
    if (n > 0) Rte_Call_DiagTester_Unlock();

    if (a == RTE_PA_UPDATE_RESTART) {
        seqSet("restarting", 0, "restart", 100, "Khởi động lại hệ thống");
        um_nv.startAfterBoot = 1; savePersist();
        Rte_Call_IoHwAb_SetEcuPower(FALSE);
        vTaskDelay(pdMS_TO_TICKS(2000));                  /* Qt sees "restarting" and restarts itself */
        Rte_Call_EcuM_Reset();
    }
    Rte_Call_IoHwAb_SetEcuPower(FALSE);
    seqSet("done", 0, "power_off", 100, "Đã tắt máy");
    portENTER_CRITICAL(&um_lock);
    um_pub.seqBusy = FALSE;
    portEXIT_CRITICAL(&um_lock);
}

void task(void *)
{
    vTaskDelay(pdMS_TO_TICKS(3000));                      /* ECU frames + Wi-Fi first */
    refreshBackupFlags();
    um_probe = true; um_probeAt = millis() + GW_UPD_PROBE_DELAY_MS;
    for (;;) {
        Rte_PowerActionType a = um_req;
        if (a != RTE_PA_NONE) {
            um_req = RTE_PA_NONE;
            if (a == RTE_PA_UPDATE_OFF || a == RTE_PA_UPDATE_RESTART) runSequence(a);
        }
        if (um_probe && (sint32)(millis() - um_probeAt) >= 0) {
            um_probe = false;
            Rte_PowerStateType p;
            (void)Rte_Read_PowerManager_State(&p);
            if (p.ecuPower == TRUE) recoveryProbe();
        }
        if (!um_catalogFetched || millis() - um_lastCatalog >= GW_UPD_CATALOG_MS) {
            if (Rte_Call_Catalog_Refresh() == TRUE) um_catalogFetched = true;
            um_lastCatalog = millis();
        }
        offerJob();
        downloadJob();
        backupJob();
        publish();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

} // namespace

void Swc_UpdateManager_Init(void)
{
    memset(um_ecu, 0, sizeof(um_ecu));
    memset(&um_pub, 0, sizeof(um_pub));
    strlcpy(um_pub.seqState, "idle", sizeof(um_pub.seqState));
    memset(&um_nv, 0, sizeof(um_nv));
    uint8 buf[sizeof(Persist)];
    if (Rte_Call_UpdStore_Load(buf, sizeof(buf)) == sizeof(Persist) && buf[0] == 'U' && buf[1] == 1u) {
        memcpy(&um_nv, buf, sizeof(um_nv));
    } else {
        um_nv.magic = 'U'; um_nv.version = 1u;
    }
    if (um_nv.startAfterBoot) {                           /* after "Cập nhật và khởi động lại" */
        um_nv.startAfterBoot = 0; savePersist();
        Rte_Call_PowerManager_SetVehicleState(RTE_VEHICLE_RUNNING);
    }
    xTaskCreatePinnedToCore(task, "swc-upd", 12288, nullptr, 2, nullptr, 1);
}

void Swc_UpdateManager_GetState(Rte_UpdateStateType *s)
{
    portENTER_CRITICAL(&um_lock);
    *s = um_pub;
    portEXIT_CRITICAL(&um_lock);
}

boolean Swc_UpdateManager_Busy(void)
{
    portENTER_CRITICAL(&um_lock);
    boolean b = um_pub.seqBusy;
    portEXIT_CRITICAL(&um_lock);
    return b;
}

Std_ReturnType Swc_UpdateManager_Decision(uint8 ecu, boolean accept)
{
    if (ecu < 1u || ecu > 3u || !um_ecu[ecu - 1].offered || Swc_UpdateManager_Busy() == TRUE) return E_NOT_OK;
    EcuCtx &c = um_ecu[ecu - 1];
    uint8 b = uint8(1u << (ecu - 1));
    if (accept == TRUE) {
        c.decision = Notif::DEC_ACCEPTED; c.rejected = false;
        if (c.dl != Notif::DL_READY) c.dl = Notif::DL_NONE;   /* the task downloads it */
        um_nv.accMask |= b; memcpy(um_nv.acc[ecu - 1], c.ver, 3);
    } else {
        c.decision = Notif::DEC_REJECTED; c.rejected = true; c.dl = Notif::DL_NONE;
        um_nv.accMask = uint8(um_nv.accMask & ~b);
        (void)Rte_Call_FirmwareStore_Remove(updPath(ecu));
    }
    c.msg[0] = 0;
    savePersist();
    postOffer(ecu);
    return E_OK;
}

Std_ReturnType Swc_UpdateManager_Retry(uint8 ecu)
{
    if (ecu < 1u || ecu > 3u) return E_NOT_OK;
    EcuCtx &c = um_ecu[ecu - 1];
    if (!c.offered || c.decision != Notif::DEC_ACCEPTED || c.dl != Notif::DL_ERROR) return E_NOT_OK;
    c.dl = Notif::DL_NONE;
    return E_OK;
}

Std_ReturnType Swc_UpdateManager_PowerAction(Rte_PowerActionType a, char *reason, uint16 n)
{
    auto no = [reason, n](const char *r) { if (reason) strlcpy(reason, r, n); return E_NOT_OK; };
    Rte_OtaStateType ota;
    (void)Rte_Read_OtaManager_State(&ota);
    if (Swc_UpdateManager_Busy() == TRUE || ota.busy == TRUE) return no("Đang cập nhật, vui lòng chờ");
    Rte_UpdateStateType s;
    Swc_UpdateManager_GetState(&s);
    switch (a) {
    case RTE_PA_START:
        Rte_Call_IoHwAb_SetEcuPower(TRUE);
        Rte_Call_PowerManager_SetVehicleState(RTE_VEHICLE_RUNNING);
        um_probe = true; um_probeAt = millis() + GW_UPD_PROBE_DELAY_MS;
        return E_OK;
    case RTE_PA_OFF:
        Rte_Call_PowerManager_SetVehicleState(RTE_VEHICLE_STOPPED);
        Rte_Call_PowerManager_SetEcuPower(FALSE);
        return E_OK;
    case RTE_PA_UPDATE_OFF:
    case RTE_PA_UPDATE_RESTART:
        if (s.anyReady == FALSE) return no("Không có bản cập nhật sẵn sàng");
        if (s.blockedLowBattery == TRUE) return no("Pin yếu – không thể cập nhật");
        portENTER_CRITICAL(&um_lock);
        um_pub.seqBusy = TRUE;                            /* busy from now: no second request */
        strlcpy(um_pub.seqState, "running", sizeof(um_pub.seqState));
        ++um_pub.revision;
        portEXIT_CRITICAL(&um_lock);
        um_req = a;
        return E_OK;
    default:
        return no("Lệnh không hợp lệ");
    }
}
