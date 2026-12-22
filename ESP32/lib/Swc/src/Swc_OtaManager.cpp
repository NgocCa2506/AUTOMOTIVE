#include "Swc_OtaManager.h"
#include "Rte.h"
#include "DiagTester_OtaFlasher.h"
#include <Arduino.h>
#include <string.h>

namespace {
portMUX_TYPE     ota_lock = portMUX_INITIALIZER_UNLOCKED;
Rte_OtaStateType ota_state;
char             ota_path[96];
uint8            ota_reqEcu;

void setStage(const char *stage, const char *msg)
{
    portENTER_CRITICAL(&ota_lock);
    strlcpy(ota_state.stage, stage, sizeof(ota_state.stage));
    strlcpy(ota_state.message, msg, sizeof(ota_state.message));
    portEXIT_CRITICAL(&ota_lock);
    Serial.printf("[OtaManager] %s: %s\n", stage, msg);
}

class Progress : public DiagTester::IOtaProgress {
public:
    void onStage(DiagTester::OtaStage s, const char *m) override {
        if (s != DiagTester::OTA_ST_DONE) setStage(DiagTester::otaStageName(s), m);
    }
    void onBytes(uint32_t sent, uint32_t total) override {
        portENTER_CRITICAL(&ota_lock);
        ota_state.sent = sent;
        ota_state.total = total;
        ota_state.percent = (uint8)((uint64_t(sent) * 95u) / (total ? total : 1u));   /* last 5 %: verify + reboot */
        portEXIT_CRITICAL(&ota_lock);
        if (((sent / 4096u) != ((sent - 1u) / 4096u)) || (sent == total))
            Serial.printf("[OtaManager] writing %lu/%lu\n", (unsigned long)sent, (unsigned long)total);
    }
};

void finish(bool ok, const char *msg, uint8 nrc)
{
    portENTER_CRITICAL(&ota_lock);
    strlcpy(ota_state.stage, ok ? "complete" : "failed", sizeof(ota_state.stage));
    strlcpy(ota_state.message, msg, sizeof(ota_state.message));
    ota_state.nrc = nrc;
    ota_state.busy = FALSE;
    ota_state.success = ok ? TRUE : FALSE;
    if (ok) ota_state.percent = 100u;
    portEXIT_CRITICAL(&ota_lock);
    Serial.printf("[OtaManager] %s: %s (NRC %02X)\n", ok ? "complete" : "failed", msg, nrc);
    Rte_Call_PowerManager_OtaFinished();
}

void yieldFn() { vTaskDelay(1); }

void otaTask(void *)
{
    DiagTester::IOtaSource *src = Rte_Call_FirmwareStore_Open(ota_path);
    if (src == nullptr) { finish(false, "Cannot open firmware file", 0u); vTaskDelete(nullptr); return; }

    setStage("checking", "Checking OTA file (header, CRC32, vectors)");
    DiagTester::OtaHeader hdr;
    DiagTester::OtaImageError e = DiagTester::otaImageCheck(*src, hdr, yieldFn);
    if (e != DiagTester::OTA_IMG_OK) {
        Rte_Call_FirmwareStore_Close(); finish(false, DiagTester::otaImageErrorText(e), 0u); vTaskDelete(nullptr); return;
    }
    if ((ota_reqEcu != 0u) && (ota_reqEcu != hdr.ecuId)) {
        Rte_Call_FirmwareStore_Close(); finish(false, "File is for another ECU", 0u); vTaskDelete(nullptr); return;
    }
    portENTER_CRITICAL(&ota_lock);
    ota_state.ecu = hdr.ecuId;
    ota_state.total = DiagTester::OTA_HEADER_SIZE + hdr.appSize;
    ota_state.crc32 = hdr.appCrc32;
    snprintf(ota_state.version, sizeof(ota_state.version), "%u.%u.%u", hdr.verMajor, hdr.verMinor, hdr.verPatch);
    portEXIT_CRITICAL(&ota_lock);

    if (Rte_Call_DiagTester_Lock(10000u) == FALSE) {
        Rte_Call_FirmwareStore_Close(); finish(false, "Diagnostic channel busy", 0u); vTaskDelete(nullptr); return;
    }
    DiagTester::IDiagLink &link = Rte_Call_DiagTester_GetLink();
    DiagTester::Uds uds(link);
    DiagTester::OtaFlasher flasher(uds, link);
    Progress prog;
    DiagTester::OtaResult r = flasher.run(*src, hdr, prog);
    Rte_Call_DiagTester_Unlock();
    Rte_Call_FirmwareStore_Close();
    finish(r.ok, r.message, r.nrc);
    vTaskDelete(nullptr);
}

bool validPath(const char *p)
{
    size_t n = strlen(p);
    return (n >= 5u) && (n < sizeof(ota_path)) && (p[0] == '/') && (strcmp(p + n - 4u, ".bin") == 0) &&
           (strstr(p, "..") == nullptr);
}
} // namespace

void Swc_OtaManager_Init(void)
{
    memset(&ota_state, 0, sizeof(ota_state));
    strlcpy(ota_state.stage, "idle", sizeof(ota_state.stage));
}

Std_ReturnType Swc_OtaManager_Start(const char *path, uint8 ecu, char *reason, uint16 reasonLen)
{
    auto no = [reason, reasonLen](const char *r) { if (reason) strlcpy(reason, r, reasonLen); return E_NOT_OK; };
    Rte_SystemStatusType sys;
    Rte_PowerStateType pwr;
    (void)Rte_Read_Bsw_SystemStatus(&sys);
    (void)Rte_Read_PowerManager_State(&pwr);
    if (sys.canOk == FALSE) return no("CAN not available");
    if (ecu > 3u) return no("ECU must be 1..3");
    if (!validPath(path) || (Rte_Call_FirmwareStore_Exists(path) == FALSE)) return no("Firmware file unavailable");
    if (pwr.vehicleState != RTE_VEHICLE_STOPPED) return no("Vehicle RUNNING: OTA not allowed");
    if (pwr.ecuPower == FALSE) return no("ECU power is OFF");

    portENTER_CRITICAL(&ota_lock);
    if (ota_state.busy == TRUE) { portEXIT_CRITICAL(&ota_lock); return no("Update already running"); }
    memset(&ota_state, 0, sizeof(ota_state));
    ota_state.busy = TRUE;
    strlcpy(ota_state.stage, "queued", sizeof(ota_state.stage));
    strlcpy(ota_state.file, path, sizeof(ota_state.file));
    strlcpy(ota_path, path, sizeof(ota_path));
    ota_reqEcu = ecu;
    portEXIT_CRITICAL(&ota_lock);

    if (xTaskCreatePinnedToCore(otaTask, "swc-ota", 8192, nullptr, 2, nullptr, 1) != pdPASS) {
        finish(false, "Cannot create OTA task", 0u);
        return no("Cannot create OTA task");
    }
    return E_OK;
}

void Swc_OtaManager_GetState(Rte_OtaStateType *s)
{
    portENTER_CRITICAL(&ota_lock);
    *s = ota_state;
    portEXIT_CRITICAL(&ota_lock);
}

boolean Swc_OtaManager_IsFileInUse(const char *path)
{
    boolean inUse;
    portENTER_CRITICAL(&ota_lock);
    inUse = ((ota_state.busy == TRUE) && (strcmp(ota_state.file, path) == 0)) ? TRUE : FALSE;
    portEXIT_CRITICAL(&ota_lock);
    return inUse;
}
