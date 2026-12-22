/**
 * @file    Dem_Cfg.h
 * @brief   Dem event IDs per ECU (index into Dem_EventCfg[] = NvM block id).
 *
 *  DTC (3-byte UDS)       Display    ECU     Meaning
 *  0x911013               B1110-13   MCU1/3  BMP280 #1 no response / wrong chip ID
 *  0x912013               B1120-13   MCU1/3  BMP280 #2 no response / wrong chip ID
 *  0x913098               B1130-98   MCU1/3  over-temperature (max of both sensors)
 *  0x914116               B1141-16   MCU1/3  BMP280 #1 low tire pressure (< 95 kPa)   [phase 8]
 *  0x914216               B1142-16   MCU1/3  BMP280 #2 low tire pressure (< 95 kPa)   [phase 8]
 *  0x921013               B1210-13   MCU2    INA219 no response / calibration lost
 *  0x922019               B1220-19   MCU2    over-current
 *  0x923016               B1230-16   MCU2    under-voltage
 *  0xC07388               U0073-88   all     CAN bus-off
 *  LM393 IR: data only, no DTC.
 */
#ifndef DEM_CFG_H
#define DEM_CFG_H

#include "Ecu_Cfg.h"

#if (ECU_HAS_INA219 == 1u)
  #define DEM_EVT_INA_COMM        0u
  #define DEM_EVT_OVERCURRENT     1u
  #define DEM_EVT_UNDERVOLTAGE    2u
#else
  #define DEM_EVT_BMP1_COMM       0u
  #define DEM_EVT_BMP2_COMM       1u
  #define DEM_EVT_OVERTEMP        2u
#endif
#define DEM_EVT_CAN_BUSOFF        3u
#if (ECU_NUM_BMP280 > 0u)
  #define DEM_EVT_LOWPRESS1       4u      /* phase 8: after bus-off so the old event ids keep their NvM block */
  #define DEM_EVT_LOWPRESS2       5u
#endif

#define DEM_DTC_CAN_BUSOFF        0xC07388u

#endif /* DEM_CFG_H */
