/**
 * @file    Com_Cfg.h
 * @brief   Com RX I-PDUs and signals (80_CAN_UDS_CONTRACT.md section 3).
 *
 *  0x1n0/0x1n1 (ECU1/3, BMP280 #1/#2): [0..1] temp s16 0.01 C [2..5] press u32 Pa [6] valid [7] alive
 *  0x120       (ECU2, INA219)        : [0..1] mV u16 [2..3] mA s16 [4..5] mW u16 [6] valid [7] alive
 *  0x1nF       (status)              : [0] IR [1] DTC confirmed [2] DTC active [3..5] version [6] faults [7] alive
 *
 *  Signal id = COM_SIG(ecu, s): one block of COM_SIGS_PER_ECU signals per ECU.
 */
#ifndef COM_CFG_H
#define COM_CFG_H

#include "Std_Types.h"

/* RX I-PDU IDs */
#define COM_RX_ECU1_DATA0     0u
#define COM_RX_ECU1_DATA1     1u
#define COM_RX_ECU1_STATUS    2u
#define COM_RX_ECU2_DATA0     3u
#define COM_RX_ECU2_STATUS    4u
#define COM_RX_ECU3_DATA0     5u
#define COM_RX_ECU3_DATA1     6u
#define COM_RX_ECU3_STATUS    7u
#define COM_NUM_RX_IPDUS      8u

/* Signals inside one ECU block */
#define COM_S_IR              0u
#define COM_S_DTC_CONFIRMED   1u
#define COM_S_DTC_ACTIVE      2u
#define COM_S_VER_MAJOR       3u
#define COM_S_VER_MINOR       4u
#define COM_S_VER_PATCH       5u
#define COM_S_FAULTS          6u
#define COM_S_ALIVE           7u
/* ECU1 / ECU3 (environment) */
#define COM_S_BMP1_TEMP       8u
#define COM_S_BMP1_PRESS      9u
#define COM_S_BMP1_VALID      10u
#define COM_S_BMP2_TEMP       11u
#define COM_S_BMP2_PRESS      12u
#define COM_S_BMP2_VALID      13u
/* ECU2 (power) */
#define COM_S_INA_MV          8u
#define COM_S_INA_MA          9u
#define COM_S_INA_MW          10u
#define COM_S_INA_VALID       11u

#define COM_SIGS_PER_ECU      14u
#define COM_SIG(ecu, s)       ((Com_SignalIdType)((((ecu) - 1u) * COM_SIGS_PER_ECU) + (s)))
#define COM_NUM_SIGNALS       (3u * COM_SIGS_PER_ECU)

typedef uint16 Com_SignalIdType;

typedef struct {
    uint8 ipdu;        /* COM_RX_xxx, 0xFF = signal not used */
    uint8 startByte;
    uint8 size;        /* 1, 2, 4 bytes, big-endian */
} Com_SignalCfgType;

extern const Com_SignalCfgType Com_SignalCfg[COM_NUM_SIGNALS];
extern const uint8             Com_StatusIPduOfEcu[3];   /* online supervision */

#endif /* COM_CFG_H */
