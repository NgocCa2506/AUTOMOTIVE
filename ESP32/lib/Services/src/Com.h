/**
 * @file    Com.h
 * @brief   Communication (AUTOSAR Com, simplified, RX only on the gateway):
 *          - static RX I-PDUs / signals (Config/Com_Cfg), byte-aligned big-endian
 *          - Com_ReceiveSignal() writes uint8 / uint16 / uint32 according to the signal size
 *          - reception deadline supervision via Com_GetIPduAge()
 */
#ifndef COM_H
#define COM_H

#include "ComStack_Types.h"
#include "Com_Cfg.h"

#define COM_SERVICE_NOT_AVAILABLE   ((uint8)0x80u)   /* signal never received */

void    Com_Init(void);
void    Com_RxIndication(PduIdType rxPduId, const PduInfoType *info);     /* from CanIf */
uint8   Com_ReceiveSignal(Com_SignalIdType signalId, void *dst);         /* E_OK / COM_SERVICE_NOT_AVAILABLE */
boolean Com_GetIPduAge(PduIdType rxPduId, uint32 *ageMs);                /* FALSE: never received */
uint32  Com_GetRxCount(PduIdType rxPduId);

#endif
