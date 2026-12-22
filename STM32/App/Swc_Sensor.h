/**
 * @file    Swc_Sensor.h
 * @brief   Sensor SWC (Environment variant MCU1/MCU3, Power variant MCU2).
 *          Uses the RTE only. Reports sensor faults / thresholds to the Dem.
 */
#ifndef SWC_SENSOR_H
#define SWC_SENSOR_H

#include "Std_Types.h"

#define SWC_REINIT_CYCLES   10u     /* x 100 ms: retry a missing sensor every 1 s */

#define SWC_FAULT_SENSOR1   0x01u   /* BMP280 #1 or INA219 not valid */
#define SWC_FAULT_SENSOR2   0x02u   /* BMP280 #2 not valid           */
#define SWC_FAULT_LOWPRESS1 0x04u   /* phase 8: low pressure DTC #1 testFailed */
#define SWC_FAULT_LOWPRESS2 0x08u   /* phase 8: low pressure DTC #2 testFailed */

typedef struct {
    sint32 tempC100;
    uint32 pressPa;
    uint8  valid;
} Swc_Sensor_EnvType;

typedef struct {
    uint16 busMv;
    sint16 currentMa;
    uint16 powerMw;
    uint8  valid;
} Swc_Sensor_PwrType;

void  Swc_Sensor_Init(void);
void  Swc_Sensor_MainFunction_100ms(void);
void  Swc_Sensor_GetEnv(uint8 idx, Swc_Sensor_EnvType *e);
void  Swc_Sensor_GetPwr(Swc_Sensor_PwrType *p);
uint8 Swc_Sensor_GetFaults(void);

#endif /* SWC_SENSOR_H */
