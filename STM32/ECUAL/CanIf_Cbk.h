/**
 * @file    CanIf_Cbk.h
 * @brief   Callbacks called by the Can driver (AUTOSAR CanIf_Cbk.h, simplified).
 */
#ifndef CANIF_CBK_H
#define CANIF_CBK_H

#include "ComStack_Types.h"

void CanIf_RxIndication(uint16 canId, uint8 dlc, const uint8 *data);
void CanIf_TxConfirmation(PduIdType txPduId);

#endif /* CANIF_CBK_H */
