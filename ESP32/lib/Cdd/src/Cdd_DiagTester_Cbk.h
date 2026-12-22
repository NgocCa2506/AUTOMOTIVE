/**
 * @file    Cdd_DiagTester_Cbk.h
 * @brief   CanIf -> CDD callback (UDS responses 0x7E8..0x7EA, upper id = ECU 1..3).
 */
#ifndef CDD_DIAGTESTER_CBK_H
#define CDD_DIAGTESTER_CBK_H

#include "ComStack_Types.h"

void Cdd_DiagTester_RxIndication(PduIdType ecu, const PduInfoType *info);

#endif
