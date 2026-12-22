/**
 * @file    Cdd_DiagTester.h
 * @brief   [CDD] ESP32 binding of the diagnostic tester:
 *          - RX: CanIf -> FreeRTOS queue (Cdd_DiagTester_RxIndication)
 *          - TX: CanIf_Transmit (CANIF_TX_DIAG_REQ / FUNC)
 *          - one UDS session at a time (lock): OTA, DTC read/clear, identification
 *          Used ONLY through the RTE (Rte_Call_DiagTester_*).
 */
#ifndef CDD_DIAGTESTER_H
#define CDD_DIAGTESTER_H

#include "Std_Types.h"
#include "Cdd_DiagTester_Cbk.h"
#include "DiagTester_Types.h"

void                    Cdd_DiagTester_Init(void);
boolean                 Cdd_DiagTester_Lock(uint32 waitMs);
void                    Cdd_DiagTester_Unlock(void);
DiagTester::IDiagLink&  Cdd_DiagTester_GetLink(void);   /* only while holding the lock */

#endif
