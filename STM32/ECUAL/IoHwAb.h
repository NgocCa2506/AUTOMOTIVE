/**
 * @file    IoHwAb.h
 * @brief   I/O Hardware Abstraction (AUTOSAR IoHwAb, simplified):
 *          LM393 IR obstacle sensor on DIO (MCU1/MCU3), debounced 3 x 10 ms.
 */
#ifndef IOHWAB_H
#define IOHWAB_H

#include "Std_Types.h"

#define IOHWAB_IR_NONE      0u
#define IOHWAB_IR_OBSTACLE  1u
#define IOHWAB_IR_DEBOUNCE  3u

void           IoHwAb_Init(void);
void           IoHwAb_MainFunction(void);                /* every 10 ms */
Std_ReturnType IoHwAb_GetIrState(uint8 *state);          /* E_NOT_OK: no IR on this ECU */

#endif /* IOHWAB_H */
