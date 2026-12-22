/**
 * @file    Tst_Led.h
 * @brief   [TEST ONLY] Test result on LED PC13 + persistent test stage (BKP_DR1).
 *
 *   RUNNING : 4 Hz
 *   PASSED  : 1 Hz
 *   FAILED  : N short blinks, 2 s pause, repeated (N = failed step)
 *   (Bootloader: 500 ms toggle)
 */
#ifndef TST_LED_H
#define TST_LED_H

#include "Std_Types.h"

typedef enum { TST_RUNNING = 0, TST_PASSED, TST_FAILED } Tst_ResultType;

void   Tst_Led_Show(Tst_ResultType r, uint8 failedStep, uint32 now);

/* Test stage that survives a software reset (backup register, lost at power off) */
uint16 Tst_Stage_Read(void);
void   Tst_Stage_Write(uint16 v);

#endif /* TST_LED_H */
