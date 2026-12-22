/**
 * @file    Swc_VehicleData.h
 * @brief   SWC (phase 7): vehicle view for the IVI built from the ECU frames (through the RTE):
 *          battery % / charging (INA219, ECU2), 4 tires (BMP280 of ECU1/ECU3, mapping in Gw_Cfg.h),
 *          mirrors (LM393 IR of ECU1 = left, ECU3 = right). Algorithms: VehicleData_Logic.
 */
#ifndef SWC_VEHICLEDATA_H
#define SWC_VEHICLEDATA_H

#include "Rte_Types.h"

void Swc_VehicleData_Init(void);
void Swc_VehicleData_MainFunction(void);                 /* any period <= 100 ms */
void Swc_VehicleData_GetState(Rte_VehicleDataType *s);

#endif
