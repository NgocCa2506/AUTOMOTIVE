/**
 * @file    Rte.h
 * @brief   RTE of the ESP32 gateway (static, hand written = what an RTE generator would emit).
 *          SWCs communicate ONLY through these functions:
 *            Rte_Read_*  : sender/receiver (data from Com, StbM, IoHwAb, other SWCs)
 *            Rte_Call_*  : client/server   (other SWCs, IoHwAb, Cdd_DiagTester, FirmwareStore)
 *          Port names follow  Rte_<Read|Call>_<Provider>_<Operation>.
 */
#ifndef RTE_H
#define RTE_H

#include "Rte_Types.h"

/* ---------------------------------------------------------------- lifecycle */
void Rte_Start(void);               /* SWC init runnables          */
void Rte_MainFunction(void);        /* cyclic runnables (main loop) */

/* ---------------------------------------------------------------- Com / StbM / Can (S/R) */
Std_ReturnType Rte_Read_Com_EcuStatus(uint8 ecu, Rte_EcuStatusType *data);
Std_ReturnType Rte_Read_Com_EnvSensor(uint8 ecu, uint8 idx, Rte_EnvSensorType *data);   /* ECU1/3, idx 0/1 */
Std_ReturnType Rte_Read_Com_PwrSensor(uint8 ecu, Rte_PwrSensorType *data);              /* ECU2 */
Std_ReturnType Rte_Read_Bsw_SystemStatus(Rte_SystemStatusType *data);

uint32         Rte_Read_Bsw_TimeMs(void);

void           Rte_Call_StbM_SetIviTime(uint32 unixSeconds);            /* phase 8 */

/* ---------------------------------------------------------------- Swc_Notification (phase 8) */
const Notif::Store &Rte_Read_Notification_Store(void);                 /* loop task only */
boolean        Rte_Call_Notification_MarkRead(uint16 id);
boolean        Rte_Call_Notification_MarkAllRead(void);
boolean        Rte_Call_Notification_Remove(uint16 id);
void           Rte_Call_Notification_DtcCleared(uint8 ecu);
uint16         Rte_Call_NotifStore_Load(uint8 *buf, uint16 max);
Std_ReturnType Rte_Call_NotifStore_Save(const uint8 *buf, uint16 len);

/* ---------------------------------------------------------------- Swc_VehicleData */
Std_ReturnType Rte_Read_VehicleData_State(Rte_VehicleDataType *data);

/* ---------------------------------------------------------------- SettingsStore (C/S, Infra NVS) */
uint16         Rte_Call_SettingsStore_Load(char *buf, uint16 max);       /* length, 0 = nothing stored */
Std_ReturnType Rte_Call_SettingsStore_Save(const char *json);

/* ---------------------------------------------------------------- Swc_UpdateManager (phase 9) */
Std_ReturnType Rte_Read_UpdateManager_State(Rte_UpdateStateType *data);
boolean        Rte_Read_UpdateManager_Busy(void);
Std_ReturnType Rte_Call_UpdateManager_Decision(uint8 ecu, boolean accept);
Std_ReturnType Rte_Call_UpdateManager_Retry(uint8 ecu);
Std_ReturnType Rte_Call_UpdateManager_PowerAction(Rte_PowerActionType a, char *reason, uint16 reasonLen);
/* notification events from other tasks (queued, applied in the loop task) */
void           Rte_Call_Notification_PostUpdate(uint8 ecu, const uint8 ver[3], const uint8 running[3], uint8 decision, uint8 dl, const char *msg);
void           Rte_Call_Notification_PostRemoveUpdate(uint8 ecu);
void           Rte_Call_Notification_PostOtaResult(uint8 ecu, uint8 code, const uint8 ver[3], const char *msg);

/* ---------------------------------------------------------------- Infra: catalog / files / reset (phase 9) */
boolean        Rte_Call_Catalog_Refresh(void);                 /* blocking HTTPS */
boolean        Rte_Call_Catalog_Latest(uint8 ecu, uint8 ver[3], char *url, uint16 urlLen);
boolean        Rte_Call_Catalog_Find(uint8 ecu, const uint8 ver[3], char *url, uint16 urlLen);
uint32         Rte_Call_Catalog_Revision(void);
boolean        Rte_Call_Catalog_Download(const char *url, const char *path);   /* blocking */
boolean        Rte_Call_FirmwareStore_Remove(const char *path);
boolean        Rte_Call_FirmwareStore_Rename(const char *from, const char *to);
DiagTester::IBackupSink* Rte_Call_FirmwareStore_BeginWrite(const char *path);
boolean        Rte_Call_FirmwareStore_EndWrite(boolean commit);
void           Rte_Call_EcuM_Reset(void);                       /* restart the gateway */
uint16         Rte_Call_UpdStore_Load(uint8 *buf, uint16 max);
Std_ReturnType Rte_Call_UpdStore_Save(const uint8 *buf, uint16 len);

/* ---------------------------------------------------------------- IoHwAb (C/S) */
void    Rte_Call_IoHwAb_SetEcuPower(boolean on);
boolean Rte_Call_IoHwAb_GetEcuPower(void);

/* ---------------------------------------------------------------- Cdd_DiagTester (C/S) */
boolean                Rte_Call_DiagTester_Lock(uint32 waitMs);
void                   Rte_Call_DiagTester_Unlock(void);
DiagTester::IDiagLink& Rte_Call_DiagTester_GetLink(void);

/* ---------------------------------------------------------------- FirmwareStore (C/S, Infra) */
boolean                  Rte_Call_FirmwareStore_Exists(const char *path);
DiagTester::IOtaSource*  Rte_Call_FirmwareStore_Open(const char *path);     /* NULL if not possible */
void                     Rte_Call_FirmwareStore_Close(void);

/* ---------------------------------------------------------------- Swc_PowerManager */
void           Rte_Call_PowerManager_SetEcuPower(boolean on);               /* OFF during OTA -> deferred */
void           Rte_Call_PowerManager_SetVehicleState(Rte_VehicleStateType s);
void           Rte_Call_PowerManager_OtaFinished(void);
Std_ReturnType Rte_Read_PowerManager_State(Rte_PowerStateType *data);

/* ---------------------------------------------------------------- Swc_OtaManager */
Std_ReturnType Rte_Call_OtaManager_Start(const char *path, uint8 ecu, char *reason, uint16 reasonLen);
Std_ReturnType Rte_Read_OtaManager_State(Rte_OtaStateType *data);
boolean        Rte_Call_OtaManager_IsFileInUse(const char *path);

/* ---------------------------------------------------------------- Swc_DiagManager */
sint32  Rte_Call_DiagManager_ReadDtcs(uint8 ecu, Rte_DtcType *out, uint8 max);   /* count / RTE_E_BUSY / <0 */
sint32  Rte_Call_DiagManager_ClearDtcs(uint8 ecu);                                /* 0 / NRC / RTE_E_BUSY / <0 */
boolean Rte_Call_DiagManager_ReadInfo(uint8 ecu, Rte_EcuInfoType *info);

#endif
