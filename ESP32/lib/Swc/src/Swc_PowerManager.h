/**
 * @file    Swc_PowerManager.h
 * @brief   SWC: ECU power relay + vehicle state (60_ESP32_GATEWAY.md "Power management").
 *          - vehicle RUNNING blocks OTA (checked by Swc_OtaManager)
 *          - power OFF requested during an OTA is deferred until the OTA ends
 */
#ifndef SWC_POWERMANAGER_H
#define SWC_POWERMANAGER_H

#include "Rte_Types.h"

void Swc_PowerManager_Init(void);
void Swc_PowerManager_SetEcuPower(boolean on);
void Swc_PowerManager_SetVehicleState(Rte_VehicleStateType s);
void Swc_PowerManager_OtaFinished(void);
void Swc_PowerManager_GetState(Rte_PowerStateType *s);

#endif
