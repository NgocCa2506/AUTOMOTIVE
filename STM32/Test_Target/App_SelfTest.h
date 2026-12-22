/**
 * @file    App_SelfTest.h
 * @brief   [TEST ONLY] Self-test inside the App (CAN loopback, 1 board):
 *          diag services, App -> Bootloader -> App hand-over (phase 3),
 *          sensors + periodic CAN frames (phase 4), DTC storage (phase 5).
 */
#ifndef APP_SELFTEST_H
#define APP_SELFTEST_H

#include "Tst_Led.h"

void           App_SelfTest_Init(void);
void           App_SelfTest_MainFunction(void);
Tst_ResultType App_SelfTest_GetResult(void);
uint8          App_SelfTest_GetFailedStep(void);

#endif /* APP_SELFTEST_H */
