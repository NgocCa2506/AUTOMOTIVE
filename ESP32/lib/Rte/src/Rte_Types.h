/**
 * @file    Rte_Types.h
 * @brief   Data types exchanged through the RTE of the gateway.
 */
#ifndef RTE_TYPES_H
#define RTE_TYPES_H

#include "Std_Types.h"
#include "DiagTester_Services.h"
#include "DiagTester_OtaImage.h"
#include "DiagTester_Backup.h"
#include "Notification_Logic.h"

typedef struct {
    boolean online;          /* status frame 0x1nF received within GW_ECU_ONLINE_TIMEOUT_MS */
    uint8   ir;              /* 0 / 1, 0xFF = ECU has no IR                     */
    uint8   dtcConfirmed;
    boolean dtcActive;
    uint8   ver[3];          /* App version, FF FF FF = unknown                */
    uint8   faults;          /* bit0 sensor #1 / INA219, bit1 sensor #2         */
    uint8   alive;
} Rte_EcuStatusType;

typedef struct { boolean valid; sint16 tempC100; uint32 pressPa; } Rte_EnvSensorType;
typedef struct { boolean valid; uint16 busMv; sint16 currentMa; uint16 powerMw; } Rte_PwrSensorType;

typedef enum { RTE_VEHICLE_STOPPED = 0, RTE_VEHICLE_RUNNING = 1 } Rte_VehicleStateType;

typedef struct {
    boolean              ecuPower;
    boolean              powerOffPending;   /* OFF requested during OTA */
    Rte_VehicleStateType vehicleState;
} Rte_PowerStateType;

typedef struct {
    boolean canOk;
    boolean timeSynced;
    uint32  unixTime;
    uint32  canRxCount;
    uint32  canTxErrors;
    uint32  timeAnswers;
    uint8   timeSource;       /* phase 8: StbM_SourceType 0 none, 1 IVI clock, 2 NTP */
} Rte_SystemStatusType;

typedef struct {
    char    stage[24];       /* idle queued checking enter_boot erasing writing verifying rebooting complete failed */
    char    message[128];
    char    file[96];
    char    version[16];
    uint8   ecu;
    uint8   nrc;
    uint32  sent;
    uint32  total;
    uint32  crc32;
    uint8   percent;
    boolean busy;
    boolean success;
} Rte_OtaStateType;

/* ---- Swc_VehicleData (phase 7) ---- */
#define RTE_TIRE_FL   0u
#define RTE_TIRE_FR   1u
#define RTE_TIRE_RL   2u
#define RTE_TIRE_RR   3u
#define RTE_NUM_TIRES 4u

typedef struct {
    boolean valid;            /* INA219 data valid                       */
    uint8   percent;          /* 0..100, 3S Li-ion curve                 */
    uint16  mv;               /* filtered pack voltage                   */
    sint16  ma;               /* > 0 discharge, < 0 charge               */
    boolean charging;
} Rte_BatteryType;

typedef struct {
    uint8   ecu;              /* source ECU 1..3                          */
    uint8   idx;              /* BMP280 0 / 1                             */
    boolean online;           /* source ECU online                        */
    boolean valid;            /* BMP280 value valid                       */
    boolean fault;            /* sensor invalid (status bit idx)          */
    boolean lowPressure;      /* phase 8: low pressure DTC testFailed (status bit 2+idx) */
    uint32  pressPa;
    sint16  tempC100;
} Rte_TireType;

typedef struct {
    Rte_BatteryType battery;
    Rte_TireType    tire[RTE_NUM_TIRES];
    boolean         mirrorLeft;    /* obstacle near the left mirror (IR)  */
    boolean         mirrorRight;
} Rte_VehicleDataType;

/* ---- Swc_UpdateManager (phase 9) ---- */
typedef enum {
    RTE_PA_NONE = 0, RTE_PA_START, RTE_PA_OFF, RTE_PA_UPDATE_OFF, RTE_PA_UPDATE_RESTART
} Rte_PowerActionType;

typedef struct {
    boolean offered;          /* newer version on Supabase than the running one */
    uint8   ver[3];           /* offered version                                */
    uint8   running[3];       /* running version (status frame), FF = unknown    */
    uint8   decision;         /* Notif::Decision                                */
    uint8   dl;               /* Notif::DlState                                 */
    boolean backup;           /* verified backup of the running version          */
    uint8   backupVer[3];
    char    msg[48];
} Rte_EcuUpdateType;

typedef struct {
    Rte_EcuUpdateType ecu[3];
    boolean anyReady;         /* accepted + downloaded + backup -> "Cập nhật và ..." available */
    boolean blockedLowBattery;/* battery < GW_UPD_MIN_BATTERY                     */
    boolean seqBusy;
    uint8   seqAction;        /* Rte_PowerActionType                            */
    char    seqState[16];     /* idle running done restarting                   */
    uint8   seqEcu;
    char    seqStep[24];      /* backup check, enter_boot, writing, trial, restoring, power_off ... */
    uint8   seqPercent;
    char    seqMsg[64];
    uint8   result[3];        /* Upd::Result of the last sequence, per ECU      */
    uint8   resultVer[3][3];
    uint32  revision;         /* +1 at every change (IVI push)                  */
} Rte_UpdateStateType;

typedef DiagTester::DtcEntry Rte_DtcType;
typedef DiagTester::EcuInfo  Rte_EcuInfoType;

#define RTE_E_BUSY   ((sint32)-100)   /* diagnostic channel used by another session (OTA) */

#endif
