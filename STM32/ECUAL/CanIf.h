/**
 * @file    CanIf.h
 * @brief   CAN Interface (AUTOSAR CanIf, simplified):
 *          - 1 controller, static PDU tables (Config/CanIf_Cfg.c)
 *          - RX routing by CAN ID to the configured upper layer callback
 *          - TX confirmation routed to the owner of the TX PDU
 */
#ifndef CANIF_H
#define CANIF_H

#include "ComStack_Types.h"
#include "CanIf_Cbk.h"

typedef void (*CanIf_UlRxIndicationFct)(PduIdType rxPduId, const PduInfoType *info);
typedef void (*CanIf_UlTxConfirmationFct)(PduIdType txPduId, Std_ReturnType result);

typedef struct {
    uint16                   canId;
    PduIdType                upperPduId;
    CanIf_UlRxIndicationFct  rxIndication;
} CanIf_RxPduCfgType;

typedef struct {
    uint16                    canId;
    PduIdType                 upperPduId;
    CanIf_UlTxConfirmationFct txConfirmation;   /* may be NULL_PTR */
} CanIf_TxPduCfgType;

#include "CanIf_Cfg.h"

Std_ReturnType CanIf_Init(void);
Std_ReturnType CanIf_Transmit(PduIdType txPduId, const PduInfoType *info);

#endif /* CANIF_H */
