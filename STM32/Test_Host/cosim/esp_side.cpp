/**
 * @file    esp_side.cpp
 * @brief   [TEST ONLY] Board replacements for the ESP32 gateway in the co-simulation:
 *          Gpt (sim time), SchM (no-op), Can_Write (sim bus), StbM (test clock),
 *          Cdd_DiagTester binding (queue on the PC), stubs of the SWCs not under test.
 *          Compiled with the ESP32 include paths ONLY.
 */
#include <deque>
#include <string.h>
#include "EspBridge.h"
#include "Std_Types.h"
#include "Gpt.h"
#include "SchM.h"
#include "Can.h"
#include "CanIf.h"
#include "Com.h"
#include "StbM.h"
#include "TimeSync.h"
#include "IoHwAb.h"
#include "Cdd_DiagTester.h"
#include "FirmwareStore.h"
#include "Rte.h"
#include "Swc_PowerManager.h"
#include "Swc_OtaManager.h"
#include "Swc_IviGateway.h"
#include "Swc_UpdateManager.h"
#include "UpdateCatalog.h"
#include "InfraApi.h"
#include "EcuM.h"
#include "Swc_Notification.h"
#include "SettingsStore.h"

extern "C" uint32_t sim_tick;
extern "C" void sim_bus_inject(uint16_t id, const uint8_t *d);

namespace {
EspBridge::StepFn stepFn;
uint32_t simTime = 0x67000000u;
bool     simSynced = true;
bool     timeTx = true;
bool     diagBusy = false;
bool     diagHeld = false;
bool     inTick = false;
uint32_t sent = 0;

class HostLink : public DiagTester::IDiagLink {
public:
    bool send(const DiagTester::CanFrame &f) override {
        /* same mapping as Cdd_DiagTester.cpp -> CanIf_Transmit */
        PduIdType pdu;
        if (f.id >= 0x7E0u && f.id <= 0x7E2u) pdu = CANIF_TX_DIAG_REQ(f.id - 0x7E0u + 1u);
        else if (f.id == 0x7DFu)              pdu = CANIF_TX_DIAG_FUNC;
        else return false;
        PduInfoType info; info.SduDataPtr = const_cast<uint8 *>(f.data); info.SduLength = f.dlc;
        return CanIf_Transmit(pdu, &info) == E_OK;
    }
    bool receive(DiagTester::CanFrame &f, uint32_t timeoutMs) override {
        uint32_t start = sim_tick;
        for (;;) {
            while (!q.empty()) { f = q.front(); q.pop_front(); if (f.id == rxId) return true; }
            if (sim_tick - start >= timeoutMs) return false;
            stepFn();
        }
    }
    void flush() override { q.clear(); }
    uint32_t nowMs() override { return sim_tick; }
    void sleepMs(uint32_t ms) override { while (ms--) stepFn(); }
    void setResponseId(uint32_t id) override { rxId = id; }
    std::deque<DiagTester::CanFrame> q;
    uint32_t rxId = 0;
} hostLink;
}

/* ---------------------------------------------------------------- board replacements */
uint32 Gpt_GetTickMs(void) { return sim_tick; }
void SchM_Enter(SchM_ExclusiveAreaType) {}
void SchM_Exit(SchM_ExclusiveAreaType) {}
boolean Can_IsReady(void) { return TRUE; }
uint32 Can_GetRxCount(void) { return 0u; }
uint32 Can_GetTxErrorCount(void) { return 0u; }
Std_ReturnType Can_Write(uint16 canId, uint8 dlc, const uint8 *data)
{
    uint8_t f[8]; memset(f, 0, 8); memcpy(f, data, dlc);
    if (canId == 0x6F0u && !timeTx) return E_OK;            /* frame lost on the bus */
    sim_bus_inject(canId, f);
    ++sent;
    return E_OK;
}
void StbM_Init(void) {}
void StbM_SetIviTime(uint32) {}
StbM_SourceType StbM_GetSource(void) { return simSynced ? STBM_SRC_NTP : STBM_SRC_NONE; }
Std_ReturnType StbM_GetCurrentTime(uint32 *t, boolean *s) { *t = simTime; *s = simSynced ? TRUE : FALSE; return E_OK; }

void Cdd_DiagTester_Init(void) {}
void Cdd_DiagTester_RxIndication(PduIdType ecu, const PduInfoType *info)
{
    DiagTester::CanFrame f; f.id = DiagTester::canIdResp((uint8_t)ecu); f.dlc = (uint8_t)info->SduLength;
    memset(f.data, 0, 8); memcpy(f.data, info->SduDataPtr, f.dlc);
    hostLink.q.push_back(f);
}
boolean Cdd_DiagTester_Lock(uint32)
{
    if (diagBusy || diagHeld) return FALSE;      /* like the FreeRTOS mutex: one UDS session at a time */
    diagHeld = true;
    return TRUE;
}
void Cdd_DiagTester_Unlock(void) { diagHeld = false; }
DiagTester::IDiagLink &Cdd_DiagTester_GetLink(void) { return hostLink; }

/* not under test in the co-simulation (board / SPIFFS / UI) */
void IoHwAb_Init(void) {}
void IoHwAb_SetEcuPower(boolean) {}
boolean IoHwAb_GetEcuPower(void) { return TRUE; }
bool FirmwareStore_Exists(const char *) { return false; }
DiagTester::IOtaSource *FirmwareStore_Open(const char *) { return nullptr; }
void FirmwareStore_Close(void) {}
void Swc_PowerManager_Init(void) {}
void Swc_PowerManager_SetEcuPower(boolean) {}
void Swc_PowerManager_SetVehicleState(Rte_VehicleStateType) {}
void Swc_PowerManager_OtaFinished(void) {}
void Swc_PowerManager_GetState(Rte_PowerStateType *s) { memset(s, 0, sizeof(*s)); s->ecuPower = TRUE; }
void Swc_OtaManager_Init(void) {}
Std_ReturnType Swc_OtaManager_Start(const char *, uint8, char *, uint16) { return E_NOT_OK; }
void Swc_OtaManager_GetState(Rte_OtaStateType *s) { memset(s, 0, sizeof(*s)); }
boolean Swc_OtaManager_IsFileInUse(const char *) { return FALSE; }
uint16_t SettingsStore_Load(char *, uint16_t) { return 0u; }
bool SettingsStore_Save(const char *) { return true; }
size_t SettingsStore_LoadBlob(const char *, uint8_t *, size_t) { return 0u; }
bool SettingsStore_SaveBlob(const char *, const uint8_t *, size_t) { return true; }
void Swc_IviGateway_Init(void) {}
/* phase 9: update manager / Supabase / files are board-only here (tested in cosim_update + unit tests) */
void Swc_UpdateManager_Init(void) {}
void Swc_UpdateManager_GetState(Rte_UpdateStateType *s) { memset(s, 0, sizeof(*s)); }
boolean Swc_UpdateManager_Busy(void) { return FALSE; }
Std_ReturnType Swc_UpdateManager_Decision(uint8, boolean) { return E_NOT_OK; }
Std_ReturnType Swc_UpdateManager_Retry(uint8) { return E_NOT_OK; }
Std_ReturnType Swc_UpdateManager_PowerAction(Rte_PowerActionType, char *, uint16) { return E_NOT_OK; }
bool UpdateCatalog_Latest(uint8_t, CatalogEntry &) { return false; }
bool UpdateCatalog_Find(uint8_t, const uint8_t *, CatalogEntry &) { return false; }
uint32_t UpdateCatalog_Revision(void) { return 0u; }
bool Infra_CatalogRefresh(void) { return false; }
bool Infra_Download(const char *, const char *) { return false; }
bool FirmwareStore_Remove(const char *) { return true; }
bool FirmwareStore_Rename(const char *, const char *) { return false; }
DiagTester::IBackupSink *FirmwareStore_BeginWrite(const char *) { return nullptr; }
bool FirmwareStore_EndWrite(bool) { return false; }
void EcuM_Reset(void) {}
void Swc_IviGateway_MainFunction(void) {}

/* ---------------------------------------------------------------- bridge */
namespace EspBridge {
void init(StepFn step)
{
    stepFn = step;
    CanIf_Init(); Com_Init(); TimeSync_Init();
    Rte_Start();
    hostLink.q.clear();
}
void canRx(uint16_t id, const uint8_t *d) { CanIf_RxIndication(id, 8u, d); }
DiagTester::IDiagLink &link() { return hostLink; }
uint32_t framesSent() { return sent; }
void readStatus(uint8_t ecu, Status &s)
{
    Rte_EcuStatusType r; Rte_Read_Com_EcuStatus(ecu, &r);
    s.online = r.online; s.ir = r.ir; s.dtcConfirmed = r.dtcConfirmed; s.dtcActive = r.dtcActive;
    memcpy(s.ver, r.ver, 3); s.faults = r.faults;
}
void readEnv(uint8_t ecu, uint8_t idx, Env &e)
{
    Rte_EnvSensorType r; Rte_Read_Com_EnvSensor(ecu, idx, &r);
    e.valid = r.valid; e.tempC100 = r.tempC100; e.pressPa = r.pressPa;
}
void readPwr(Pwr &p)
{
    Rte_PwrSensorType r; Rte_Read_Com_PwrSensor(2u, &r);
    p.valid = r.valid; p.busMv = r.busMv; p.currentMa = r.currentMa; p.powerMw = r.powerMw;
}
void setTime(uint32_t t, bool s) { simTime = t; simSynced = s; }
void setTimeTxEnabled(bool en) { timeTx = en; }
uint32_t timeAnswers() { return TimeSync_GetAnswerCount(); }
uint32_t unknownRx() { return CanIf_GetUnknownRxCount(); }
int readDtcs(uint8_t ecu, DiagTester::DtcEntry *out, uint8_t max) { return (int)Rte_Call_DiagManager_ReadDtcs(ecu, out, max); }
int clearDtcs(uint8_t ecu) { return (int)Rte_Call_DiagManager_ClearDtcs(ecu); }
bool readInfo(uint8_t ecu, DiagTester::EcuInfo &i) { return Rte_Call_DiagManager_ReadInfo(ecu, &i) == TRUE; }
void setDiagBusy(bool b) { diagBusy = b; }
void tick()
{
    if (inTick) return;                           /* a blocking UDS read steps the simulation */
    inTick = true;
    Rte_MainFunction();
    inTick = false;
}
void readVehicle(Vehicle &v)
{
    Rte_VehicleDataType r; Rte_Read_VehicleData_State(&r);
    v.battValid = r.battery.valid; v.percent = r.battery.percent; v.mv = r.battery.mv; v.ma = r.battery.ma;
    v.charging = r.battery.charging;
    for (int i = 0; i < 4; ++i) {
        v.tire[i].ecu = r.tire[i].ecu; v.tire[i].idx = r.tire[i].idx; v.tire[i].online = r.tire[i].online;
        v.tire[i].valid = r.tire[i].valid; v.tire[i].fault = r.tire[i].fault; v.tire[i].pressPa = r.tire[i].pressPa;
        v.tire[i].lowPressure = r.tire[i].lowPressure;
        v.tire[i].tempC100 = r.tire[i].tempC100;
    }
    v.mirrorLeft = r.mirrorLeft; v.mirrorRight = r.mirrorRight;
}
int notifications(Notification *out, int max)
{
    const Notif::Store &s = Rte_Read_Notification_Store();
    int n = 0;
    for (uint8_t i = 0; i < s.count() && n < max; ++i, ++n) {
        const Notif::Item &it = s.at(i);
        out[n].id = it.id; out[n].kind = it.kind; out[n].ecu = it.ecu; out[n].read = it.read; out[n].active = it.active;
        out[n].dtc = it.dtc; out[n].time = it.time; out[n].pos = it.pos; out[n].occurrence = it.occurrence; out[n].value = it.value;
    }
    return n;
}
int unreadNotifications() { return Rte_Read_Notification_Store().unread(); }
void postUpdateOffer(uint8_t ecu, uint8_t a, uint8_t b, uint8_t c, uint8_t dec, uint8_t dl)
{
    const uint8 v[3] = { a, b, c }, run[3] = { 1, 4, 2 };
    Rte_Call_Notification_PostUpdate(ecu, v, run, dec, dl, "");
}
void postRemoveOffer(uint8_t ecu) { Rte_Call_Notification_PostRemoveUpdate(ecu); }
void postOtaResult(uint8_t ecu, uint8_t code) { const uint8 v[3] = { 1, 4, 2 }; Rte_Call_Notification_PostOtaResult(ecu, code, v, "x"); }
void notificationDtcCleared(uint8_t ecu) { Rte_Call_Notification_DtcCleared(ecu); }
void markAllRead() { (void)Rte_Call_Notification_MarkAllRead(); }
void runGatewayOnly(uint32_t ms) { while (ms--) { sim_tick++; tick(); } }
}
