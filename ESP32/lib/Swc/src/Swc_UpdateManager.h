/**
 * @file    Swc_UpdateManager.h
 * @brief   SWC (phase 9): firmware updates of the 3 ECUs, decided by the user on the IVI.
 *          Own FreeRTOS task "swc-upd" (blocking HTTPS + UDS). ESP32/docs/STM32_OTA.md.
 *
 *  - catalog: Supabase table every 30 s -> newer version than the running one (status frame)
 *    -> offer (notification "Có bản cập nhật"); rejected -> offered again after the next start
 *  - accept -> download to /upd_mcuN.bin + full check; reject -> file removed
 *  - backup of the RUNNING firmware: UDS 0x23 -> /bk_mcuN.bin (fallback: same version from Supabase)
 *  - power actions from the lock menu: START, OFF, UPDATE_OFF, UPDATE_RESTART
 *    update sequence = Update_Logic::updateEcu() per ECU (order 1, 3, 2): retries, trial 10 s,
 *    rollback to the backup; then relay off / gateway restart
 *  - at start: ECU stuck in the bootloader (or interrupted update) -> recoverEcu() with the backup
 */
#ifndef SWC_UPDATEMANAGER_H
#define SWC_UPDATEMANAGER_H

#include "Rte_Types.h"

void           Swc_UpdateManager_Init(void);
void           Swc_UpdateManager_GetState(Rte_UpdateStateType *s);
boolean        Swc_UpdateManager_Busy(void);
Std_ReturnType Swc_UpdateManager_Decision(uint8 ecu, boolean accept);
Std_ReturnType Swc_UpdateManager_Retry(uint8 ecu);
Std_ReturnType Swc_UpdateManager_PowerAction(Rte_PowerActionType a, char *reason, uint16 reasonLen);

#endif
