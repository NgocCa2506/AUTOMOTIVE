/**
 * @file    Rte.cpp
 * @brief   Static RTE implementation.
 */
#include "Rte.h"
#include "Com.h"
#include "Can.h"
#include "StbM.h"
#include "TimeSync.h"
#include "IoHwAb.h"
#include "Cdd_DiagTester.h"
#include "FirmwareStore.h"
#include "Gw_Cfg.h"
#include "Swc_PowerManager.h"
#include "Swc_OtaManager.h"
#include "Swc_DiagManager.h"
#include "Swc_IviGateway.h"
#include "Swc_VehicleData.h"
#include "Swc_UpdateManager.h"
#include "UpdateCatalog.h"
#include "InfraApi.h"
#include "EcuM.h"
#include "Swc_Notification.h"
#include "SettingsStore.h"
#include "Gpt.h"
#include <string.h>

/* ---------------------------------------------------------------- lifecycle */
void Rte_Start(void)
{
    Swc_PowerManager_Init();
    Swc_OtaManager_Init();
    Swc_DiagManager_Init();
    Swc_VehicleData_Init();
    Swc_UpdateManager_Init();
    Swc_Notification_Init();
    Swc_IviGateway_Init();
}

void Rte_MainFunction(void)
{
    Swc_VehicleData_MainFunction();
    Swc_Notification_MainFunction();
    Swc_IviGateway_MainFunction();
}

uint32 Rte_Read_Bsw_TimeMs(void) { return Gpt_GetTickMs(); }

void Rte_Call_StbM_SetIviTime(uint32 unixSeconds) { StbM_SetIviTime(unixSeconds); }

/* ---------------------------------------------------------------- Swc_Notification */
const Notif::Store &Rte_Read_Notification_Store(void)    { return Swc_Notification_GetStore(); }
boolean Rte_Call_Notification_MarkRead(uint16 id)        { return Swc_Notification_MarkRead(id); }
boolean Rte_Call_Notification_MarkAllRead(void)          { return Swc_Notification_MarkAllRead(); }
boolean Rte_Call_Notification_Remove(uint16 id)          { return Swc_Notification_Remove(id); }
void    Rte_Call_Notification_DtcCleared(uint8 ecu)      { Swc_Notification_DtcCleared(ecu); }
uint16  Rte_Call_NotifStore_Load(uint8 *buf, uint16 max) { return (uint16)SettingsStore_LoadBlob("notif", buf, max); }
Std_ReturnType Rte_Call_NotifStore_Save(const uint8 *buf, uint16 len)
{
    return SettingsStore_SaveBlob("notif", buf, len) ? E_OK : E_NOT_OK;
}

/* ---------------------------------------------------------------- Swc_VehicleData */
Std_ReturnType Rte_Read_VehicleData_State(Rte_VehicleDataType *d) { Swc_VehicleData_GetState(d); return E_OK; }

/* ---------------------------------------------------------------- SettingsStore */
uint16         Rte_Call_SettingsStore_Load(char *buf, uint16 max) { return SettingsStore_Load(buf, max); }
Std_ReturnType Rte_Call_SettingsStore_Save(const char *json)      { return SettingsStore_Save(json) ? E_OK : E_NOT_OK; }

/* ---------------------------------------------------------------- Com */
static uint8 Rte_Sig8(uint8 ecu, uint8 s)   { uint8 v = 0u;  (void)Com_ReceiveSignal(COM_SIG(ecu, s), &v); return v; }
static uint16 Rte_Sig16(uint8 ecu, uint8 s) { uint16 v = 0u; (void)Com_ReceiveSignal(COM_SIG(ecu, s), &v); return v; }
static uint32 Rte_Sig32(uint8 ecu, uint8 s) { uint32 v = 0u; (void)Com_ReceiveSignal(COM_SIG(ecu, s), &v); return v; }

Std_ReturnType Rte_Read_Com_EcuStatus(uint8 ecu, Rte_EcuStatusType *d)
{
    uint32 age = 0u;
    if ((ecu < 1u) || (ecu > GW_NUM_ECUS)) { return E_NOT_OK; }
    boolean rec = Com_GetIPduAge(Com_StatusIPduOfEcu[ecu - 1u], &age);
    d->online       = ((rec == TRUE) && (age <= GW_ECU_ONLINE_TIMEOUT_MS)) ? TRUE : FALSE;
    if (rec == FALSE) {
        memset(d, 0, sizeof(*d));
        d->ir = 0xFFu; d->ver[0] = d->ver[1] = d->ver[2] = 0xFFu;
        return E_OK;
    }
    d->ir           = Rte_Sig8(ecu, COM_S_IR);
    d->dtcConfirmed = Rte_Sig8(ecu, COM_S_DTC_CONFIRMED);
    d->dtcActive    = (Rte_Sig8(ecu, COM_S_DTC_ACTIVE) != 0u) ? TRUE : FALSE;
    d->ver[0]       = Rte_Sig8(ecu, COM_S_VER_MAJOR);
    d->ver[1]       = Rte_Sig8(ecu, COM_S_VER_MINOR);
    d->ver[2]       = Rte_Sig8(ecu, COM_S_VER_PATCH);
    d->faults       = Rte_Sig8(ecu, COM_S_FAULTS);
    d->alive        = Rte_Sig8(ecu, COM_S_ALIVE);
    return E_OK;
}

Std_ReturnType Rte_Read_Com_EnvSensor(uint8 ecu, uint8 idx, Rte_EnvSensorType *d)
{
    if (((ecu != 1u) && (ecu != 3u)) || (idx > 1u)) { return E_NOT_OK; }
    uint8 base = (idx == 0u) ? COM_S_BMP1_TEMP : COM_S_BMP2_TEMP;
    d->tempC100 = (sint16)Rte_Sig16(ecu, base);
    d->pressPa  = Rte_Sig32(ecu, (uint8)(base + 1u));
    d->valid    = (Rte_Sig8(ecu, (uint8)(base + 2u)) == 1u) ? TRUE : FALSE;
    return E_OK;
}

Std_ReturnType Rte_Read_Com_PwrSensor(uint8 ecu, Rte_PwrSensorType *d)
{
    if (ecu != 2u) { return E_NOT_OK; }
    d->busMv     = Rte_Sig16(ecu, COM_S_INA_MV);
    d->currentMa = (sint16)Rte_Sig16(ecu, COM_S_INA_MA);
    d->powerMw   = Rte_Sig16(ecu, COM_S_INA_MW);
    d->valid     = (Rte_Sig8(ecu, COM_S_INA_VALID) == 1u) ? TRUE : FALSE;
    return E_OK;
}

Std_ReturnType Rte_Read_Bsw_SystemStatus(Rte_SystemStatusType *d)
{
    d->canOk       = Can_IsReady();
    d->canRxCount  = Can_GetRxCount();
    d->canTxErrors = Can_GetTxErrorCount();
    d->timeAnswers = TimeSync_GetAnswerCount();
    d->timeSource  = (uint8)StbM_GetSource();
    return StbM_GetCurrentTime(&d->unixTime, &d->timeSynced);
}

/* ---------------------------------------------------------------- IoHwAb */
void    Rte_Call_IoHwAb_SetEcuPower(boolean on) { IoHwAb_SetEcuPower(on); }
boolean Rte_Call_IoHwAb_GetEcuPower(void)       { return IoHwAb_GetEcuPower(); }

/* ---------------------------------------------------------------- Cdd_DiagTester */
boolean                Rte_Call_DiagTester_Lock(uint32 waitMs) { return Cdd_DiagTester_Lock(waitMs); }
void                   Rte_Call_DiagTester_Unlock(void)        { Cdd_DiagTester_Unlock(); }
DiagTester::IDiagLink& Rte_Call_DiagTester_GetLink(void)       { return Cdd_DiagTester_GetLink(); }

/* ---------------------------------------------------------------- FirmwareStore */
boolean                 Rte_Call_FirmwareStore_Exists(const char *p) { return FirmwareStore_Exists(p) ? TRUE : FALSE; }
DiagTester::IOtaSource* Rte_Call_FirmwareStore_Open(const char *p)   { return FirmwareStore_Open(p); }
void                    Rte_Call_FirmwareStore_Close(void)           { FirmwareStore_Close(); }

/* ---------------------------------------------------------------- Swc_PowerManager */
void           Rte_Call_PowerManager_SetEcuPower(boolean on)                { Swc_PowerManager_SetEcuPower(on); }
void           Rte_Call_PowerManager_SetVehicleState(Rte_VehicleStateType s) { Swc_PowerManager_SetVehicleState(s); }
void           Rte_Call_PowerManager_OtaFinished(void)                      { Swc_PowerManager_OtaFinished(); }
Std_ReturnType Rte_Read_PowerManager_State(Rte_PowerStateType *d)           { Swc_PowerManager_GetState(d); return E_OK; }

/* ---------------------------------------------------------------- Swc_OtaManager */
Std_ReturnType Rte_Call_OtaManager_Start(const char *p, uint8 ecu, char *reason, uint16 n)
{
    return Swc_OtaManager_Start(p, ecu, reason, n);
}
Std_ReturnType Rte_Read_OtaManager_State(Rte_OtaStateType *d) { Swc_OtaManager_GetState(d); return E_OK; }
boolean        Rte_Call_OtaManager_IsFileInUse(const char *p) { return Swc_OtaManager_IsFileInUse(p); }

/* ---------------------------------------------------------------- Swc_DiagManager */
sint32  Rte_Call_DiagManager_ReadDtcs(uint8 ecu, Rte_DtcType *o, uint8 max) { return Swc_DiagManager_ReadDtcs(ecu, o, max); }
sint32  Rte_Call_DiagManager_ClearDtcs(uint8 ecu)                         { return Swc_DiagManager_ClearDtcs(ecu); }
boolean Rte_Call_DiagManager_ReadInfo(uint8 ecu, Rte_EcuInfoType *i)       { return Swc_DiagManager_ReadInfo(ecu, i); }

/* ---------------------------------------------------------------- Swc_UpdateManager (phase 9) */
Std_ReturnType Rte_Read_UpdateManager_State(Rte_UpdateStateType *d) { Swc_UpdateManager_GetState(d); return E_OK; }
boolean        Rte_Read_UpdateManager_Busy(void)                     { return Swc_UpdateManager_Busy(); }
Std_ReturnType Rte_Call_UpdateManager_Decision(uint8 ecu, boolean accept) { return Swc_UpdateManager_Decision(ecu, accept); }
Std_ReturnType Rte_Call_UpdateManager_Retry(uint8 ecu)              { return Swc_UpdateManager_Retry(ecu); }
Std_ReturnType Rte_Call_UpdateManager_PowerAction(Rte_PowerActionType a, char *r, uint16 n) { return Swc_UpdateManager_PowerAction(a, r, n); }

/* ---------------------------------------------------------------- Infra (phase 9) */
boolean Rte_Call_Catalog_Refresh(void) { return Infra_CatalogRefresh() ? TRUE : FALSE; }
boolean Rte_Call_Catalog_Latest(uint8 ecu, uint8 ver[3], char *url, uint16 n)
{
    CatalogEntry e;
    if (!UpdateCatalog_Latest(ecu, e)) { return FALSE; }
    memcpy(ver, e.ver, 3);
    strncpy(url, e.url, n - 1u); url[n - 1u] = 0;
    return TRUE;
}
boolean Rte_Call_Catalog_Find(uint8 ecu, const uint8 ver[3], char *url, uint16 n)
{
    CatalogEntry e;
    if (!UpdateCatalog_Find(ecu, ver, e)) { return FALSE; }
    strncpy(url, e.url, n - 1u); url[n - 1u] = 0;
    return TRUE;
}
uint32  Rte_Call_Catalog_Revision(void) { return UpdateCatalog_Revision(); }
boolean Rte_Call_Catalog_Download(const char *url, const char *path) { return Infra_Download(url, path) ? TRUE : FALSE; }
boolean Rte_Call_FirmwareStore_Remove(const char *p) { return FirmwareStore_Remove(p) ? TRUE : FALSE; }
boolean Rte_Call_FirmwareStore_Rename(const char *a, const char *b) { return FirmwareStore_Rename(a, b) ? TRUE : FALSE; }
DiagTester::IBackupSink* Rte_Call_FirmwareStore_BeginWrite(const char *p) { return FirmwareStore_BeginWrite(p); }
boolean Rte_Call_FirmwareStore_EndWrite(boolean c) { return FirmwareStore_EndWrite(c == TRUE) ? TRUE : FALSE; }
void    Rte_Call_EcuM_Reset(void) { EcuM_Reset(); }
uint16  Rte_Call_UpdStore_Load(uint8 *b, uint16 n) { return (uint16)SettingsStore_LoadBlob("upd", b, n); }
Std_ReturnType Rte_Call_UpdStore_Save(const uint8 *b, uint16 n) { return SettingsStore_SaveBlob("upd", b, n) ? E_OK : E_NOT_OK; }

void Rte_Call_Notification_PostUpdate(uint8 ecu, const uint8 ver[3], const uint8 running[3], uint8 dec, uint8 dl, const char *msg)
{ Swc_Notification_PostUpdate(ecu, ver, running, dec, dl, msg); }
void Rte_Call_Notification_PostRemoveUpdate(uint8 ecu) { Swc_Notification_PostRemoveUpdate(ecu); }
void Rte_Call_Notification_PostOtaResult(uint8 ecu, uint8 code, const uint8 ver[3], const char *msg)
{ Swc_Notification_PostOtaResult(ecu, code, ver, msg); }
