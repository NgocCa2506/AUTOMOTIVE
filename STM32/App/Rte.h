/**
 * @file    Rte.h
 * @brief   RTE (hand-written, static) between the sensor SWC and the BSW:
 *          CDD BMP280 / CDD INA219 / IoHwAb / Com / Dem / BootIf, and the Dcm data services.
 *          The SWC only uses Rte_* functions -> no direct BSW include in Swc_Sensor.c.
 */
#ifndef RTE_H
#define RTE_H

#include "Std_Types.h"
#include "Ecu_Cfg.h"
#include "Dem.h"

/* ---------------------------------------------------- client/server */
#if (ECU_NUM_BMP280 > 0u)
Std_ReturnType Rte_Call_Env_InitSensor(uint8 idx);
boolean        Rte_Call_Env_IsReady(uint8 idx);
Std_ReturnType Rte_Call_Env_ReadSensor(uint8 idx, sint32 *tempC100, uint32 *pressPa);
#endif
#if (ECU_HAS_INA219 == 1u)
Std_ReturnType Rte_Call_Pwr_InitSensor(void);
boolean        Rte_Call_Pwr_IsReady(void);
Std_ReturnType Rte_Call_Pwr_ReadSensor(uint16 *busMv, sint16 *currentMa, uint16 *powerMw);
#endif
Std_ReturnType Rte_Call_Dem_SetEventStatus(Dem_EventIdType id, Dem_EventStatusType st);
boolean        Rte_Call_Dem_GetEventFailed(Dem_EventIdType id);

/* ---------------------------------------------------- sender/receiver */
Std_ReturnType Rte_Read_IrState(uint8 *state);                 /* 1 obstacle, 0 none, FF n/a */
Std_ReturnType Rte_Read_AppVersion(uint8 *ver3);
#if (ECU_NUM_BMP280 > 0u)
Std_ReturnType Rte_Write_EnvData(uint8 idx, sint32 tempC100, uint32 pressPa, uint8 valid, uint8 alive);
#endif
#if (ECU_HAS_INA219 == 1u)
Std_ReturnType Rte_Write_PwrData(uint16 busMv, sint16 currentMa, uint16 powerMw, uint8 valid, uint8 alive);
#endif
Std_ReturnType Rte_Write_EcuStatus(uint8 ir, uint8 faults, const uint8 *ver3, uint8 alive);

/* ---------------------------------------------------- lifecycle / runnables */
void Rte_Start(void);
void Rte_MainFunction_10ms(void);
void Rte_MainFunction_100ms(void);      /* SWC + [project-specific] CAN bus-off monitor */

/* ---------------------------------------------------- BSW callbacks */
void Rte_DemCbk_GetFreezeFrame(uint8 *ff);                 /* Dem: 12 bytes          */
void Rte_DemCbk_RequestTime(void);                         /* Dem: ask the ESP32     */
void Rte_COMCbk_TimeSync(const uint8 *data, uint8 len);    /* Com: 0x6F0 received    */

/* ---------------------------------------------------- Dcm data services (DIDs) */
Std_ReturnType Rte_DcmRead_0101(uint8 *out);   /* BMP280 #1: T(2) P(4) valid(1) */
Std_ReturnType Rte_DcmRead_0102(uint8 *out);   /* BMP280 #2                     */
Std_ReturnType Rte_DcmRead_0103(uint8 *out);   /* IR state (1)                  */
Std_ReturnType Rte_DcmRead_0201(uint8 *out);   /* INA219: V(2) I(2) P(2) valid  */

#endif /* RTE_H */
