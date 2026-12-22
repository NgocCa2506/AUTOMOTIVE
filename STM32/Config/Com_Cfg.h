/**
 * @file    Com_Cfg.h
 * @brief   Com I-PDUs and signals (80_CAN_UDS_CONTRACT.md sections 3 and 4).
 *
 *  0x1n0 DATA0 / 0x1n1 DATA1 (MCU1/3: BMP280 #1 / #2):
 *      [0..1] temp s16 0.01 degC  [2..5] pressure u32 Pa  [6] valid  [7] alive
 *  0x120 DATA0 (MCU2: INA219):
 *      [0..1] bus mV u16  [2..3] current mA s16  [4..5] power mW u16  [6] valid  [7] alive
 *  0x1nF STATUS:
 *      [0] IR (1 obstacle / 0 none / FF no IR)  [1] DTC confirmed count  [2] DTC active
 *      [3..5] App version major/minor/patch  [6] fault bitmap (bit0/1 sensor #1/#2 invalid, bit2/3 low pressure DTC #1/#2)  [7] alive
 *  0x6F0+n TIME_REQ (event): [0] 0x01
 *  RX 0x6F0 TIME_SYNC: [0..3] unix time u32  [4] 1 = synchronised (NTP) / 0 = not
 */
#ifndef COM_CFG_H
#define COM_CFG_H

#include "Ecu_Cfg.h"

#define COM_TX_PERIOD_MS    100u

#define COM_IPDU_DATA0      0u
#define COM_IPDU_DATA1      1u
#define COM_IPDU_STATUS     2u
#define COM_IPDU_TIME_REQ   3u
#define COM_NUM_IPDUS       4u

#define COM_RX_TIME_SYNC    0u
#define COM_NUM_RX_IPDUS    1u

typedef enum {
#if (ECU_NUM_BMP280 > 0u)
    COM_SIG_BMP1_TEMP = 0, COM_SIG_BMP1_PRESS, COM_SIG_BMP1_VALID, COM_SIG_BMP1_ALIVE,
    COM_SIG_BMP2_TEMP,     COM_SIG_BMP2_PRESS, COM_SIG_BMP2_VALID, COM_SIG_BMP2_ALIVE,
#endif
#if (ECU_HAS_INA219 == 1u)
    COM_SIG_INA_BUS_MV = 0, COM_SIG_INA_CURRENT, COM_SIG_INA_POWER, COM_SIG_INA_VALID, COM_SIG_INA_ALIVE,
#endif
    COM_SIG_STAT_IR,
    COM_SIG_STAT_DTC_CNT,
    COM_SIG_STAT_DTC_ACTIVE,
    COM_SIG_STAT_VER_MAJOR,
    COM_SIG_STAT_VER_MINOR,
    COM_SIG_STAT_VER_PATCH,
    COM_SIG_STAT_FAULTS,
    COM_SIG_STAT_ALIVE,
    COM_SIG_TIME_REQ,
    COM_NUM_SIGNALS
} Com_SignalIdType;

#endif /* COM_CFG_H */
