/**
 * @file    Dem_Cfg.c
 */
#include "Dem.h"
#include "Dem_Cfg.h"
#include "Rte.h"

const Dem_EventCfgType Dem_EventCfg[] = {
#if (ECU_HAS_INA219 == 1u)
    { 0x921013u },   /* DEM_EVT_INA_COMM     */
    { 0x922019u },   /* DEM_EVT_OVERCURRENT  */
    { 0x923016u },   /* DEM_EVT_UNDERVOLTAGE */
#else
    { 0x911013u },   /* DEM_EVT_BMP1_COMM    */
    { 0x912013u },   /* DEM_EVT_BMP2_COMM    */
    { 0x913098u },   /* DEM_EVT_OVERTEMP     */
#endif
    { DEM_DTC_CAN_BUSOFF },   /* DEM_EVT_CAN_BUSOFF */
#if (ECU_NUM_BMP280 > 0u)
    { 0x914116u },   /* DEM_EVT_LOWPRESS1    */
    { 0x914216u },   /* DEM_EVT_LOWPRESS2    */
#endif
};
const uint8 Dem_NumEvents = (uint8)(sizeof(Dem_EventCfg) / sizeof(Dem_EventCfg[0]));

/* Callouts (implemented in the RTE) */
const Dem_FreezeFrameFncType Dem_FreezeFrameFnc = Rte_DemCbk_GetFreezeFrame;
const Dem_RequestTimeFncType Dem_RequestTimeFnc = Rte_DemCbk_RequestTime;
