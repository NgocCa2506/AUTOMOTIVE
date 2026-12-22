/**
 * @file    Swc_OtaManager.h
 * @brief   SWC: STM32 update over CAN (UDS) in its own FreeRTOS task.
 *          File: ota_mcuN_vX.Y.Z.bin = [App Header 1 KB][App] from 'make' (Auto_STM32).
 *          Preconditions: CAN OK, vehicle STOPPED, ECU power ON, no other update.
 */
#ifndef SWC_OTAMANAGER_H
#define SWC_OTAMANAGER_H

#include "Rte_Types.h"

void           Swc_OtaManager_Init(void);
Std_ReturnType Swc_OtaManager_Start(const char *path, uint8 ecu, char *reason, uint16 reasonLen);   /* ecu 0 = from header */
void           Swc_OtaManager_GetState(Rte_OtaStateType *s);
boolean        Swc_OtaManager_IsFileInUse(const char *path);

#endif
