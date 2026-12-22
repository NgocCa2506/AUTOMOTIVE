/**
 * @file    Tst_ComMon.h
 * @brief   [TEST ONLY] Monitor of the ECU's own periodic frames (CAN loopback self-test).
 *          Slot 0 = DATA0, 1 = DATA1, 2 = STATUS.
 */
#ifndef TST_COMMON_H
#define TST_COMMON_H

#include "ComStack_Types.h"

void   Tst_ComMon_Reset(void);
uint16 Tst_ComMon_GetCount(uint8 slot);
const uint8 *Tst_ComMon_GetLast(uint8 slot);
void   Tst_ComMon_RxIndication(PduIdType rxPduId, const PduInfoType *info);

#endif /* TST_COMMON_H */
