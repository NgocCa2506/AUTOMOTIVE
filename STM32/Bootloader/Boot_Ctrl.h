/**
 * @file    Boot_Ctrl.h
 * @brief   [project-specific] Bootloader start-up decision, release to App, jump.
 */
#ifndef BOOT_CTRL_H
#define BOOT_CTRL_H

#include "Std_Types.h"

typedef enum {
    BOOT_DECISION_JUMP_APP = 0,   /* no request + valid App                 */
    BOOT_DECISION_STAY_PROG,      /* OTA Flag = OTA_REQUEST for this ECU    */
    BOOT_DECISION_STAY_NO_APP     /* no valid App -> wait for tester        */
} Boot_DecisionType;

/* Boot window (phase 9): with a valid App the bootloader still listens BOOT_WINDOW_MS on CAN before
 * jumping. A "10 02" received in this window keeps the ECU in the bootloader (Programming session).
 * Needed to recover an App that is valid (CRC) but hangs / does not answer UDS: the ESP32 power-cycles
 * the ECU with the relay and sends 10 02 repeatedly (ESP32/docs/STM32_OTA.md). */
#define BOOT_WINDOW_MS   100u

Boot_DecisionType Boot_Decide(void);
boolean           Boot_WindowHold(uint8 activeSession);   /* TRUE: stay in the bootloader */
boolean           Boot_ReleaseToApp(void);   /* App valid -> clear OTA Flag, TRUE */
void              Boot_JumpToApp(void);

#endif /* BOOT_CTRL_H */
