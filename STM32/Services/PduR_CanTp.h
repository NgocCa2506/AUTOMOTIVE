/**
 * @file    PduR_CanTp.h
 * @brief   PduR API used by CanTp (AUTOSAR PduR, simplified: no CopyRxData/CopyTxData,
 *          the complete N-SDU is indicated at once).
 */
#ifndef PDUR_CANTP_H
#define PDUR_CANTP_H

#include "ComStack_Types.h"

void PduR_CanTpRxIndication(PduIdType rxPduId, const PduInfoType *info);
void PduR_CanTpTxConfirmation(PduIdType txPduId, Std_ReturnType result);

#endif /* PDUR_CANTP_H */
