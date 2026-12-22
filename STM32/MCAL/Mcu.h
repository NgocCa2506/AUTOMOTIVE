/**
 * @file    Mcu.h
 * @brief   MCU driver (AUTOSAR Mcu, simplified): clock tree + reset.
 */
#ifndef MCU_H
#define MCU_H

#include "Std_Types.h"

typedef enum {
    MCU_POWER_ON_RESET = 0,
    MCU_WATCHDOG_RESET,
    MCU_SW_RESET,
    MCU_PIN_RESET,
    MCU_RESET_UNDEFINED
} Mcu_ResetType;

void          Mcu_Init(void);           /* HSE 8MHz -> PLL 72MHz (fallback HSI 64MHz) */
uint32        Mcu_GetSysClk(void);
uint32        Mcu_GetApb1Freq(void);
uint32        Mcu_GetApb2Freq(void);
boolean       Mcu_IsHseUsed(void);
Mcu_ResetType Mcu_GetResetReason(void);
void          Mcu_PerformReset(void);

#endif /* MCU_H */
