/**
 * @file    CanIf.h
 * @brief   CAN Interface (AUTOSAR CanIf, simplified): static RX routing by CAN ID to
 *          Com / Cdd_DiagTester / TimeSync, TX by PDU ID (Config/CanIf_Cfg).
 */
#ifndef CANIF_H
#define CANIF_H

#include "ComStack_Types.h"
#include "CanIf_Cbk.h"
#include "CanIf_Cfg.h"

void           CanIf_Init(void);
Std_ReturnType CanIf_Transmit(PduIdType txPduId, const PduInfoType *info);
uint32         CanIf_GetUnknownRxCount(void);

#endif
