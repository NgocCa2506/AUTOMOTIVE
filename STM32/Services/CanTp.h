/**
 * @file    CanTp.h
 * @brief   ISO 15765-2 transport layer (AUTOSAR CanTp, simplified):
 *          - 1 physical + 1 functional RX channel, 1 TX channel (half duplex use by Dcm)
 *          - Classic CAN, DLC 8, padding 0xAA
 *          - Our FlowControl: CTS, BS = 0, STmin = 1 ms
 *          - TX data is referenced (no CopyTxData callbacks)
 *          - N_As / N_Bs / N_Cr = 1000 ms
 */
#ifndef CANTP_H
#define CANTP_H

#include "ComStack_Types.h"

#define CANTP_RX_PHYS       0u
#define CANTP_RX_FUNC       1u
#define CANTP_TX_DIAG       0u

#define CANTP_BUF_SIZE      264u    /* >= 2 + 256 (UDS 0x36 block) */
#define CANTP_PADDING       0xAAu
#define CANTP_FC_BS         0u
#define CANTP_FC_STMIN      1u      /* ms */
#define CANTP_TIMEOUT_MS    1000u

void           CanTp_Init(void);
void           CanTp_MainFunction(void);                                     /* every 1 ms */
Std_ReturnType CanTp_Transmit(PduIdType txSduId, const PduInfoType *info);
void           CanTp_RxIndication(PduIdType rxPduId, const PduInfoType *info);   /* from CanIf */
void           CanTp_TxConfirmation(PduIdType txPduId, Std_ReturnType result);   /* from CanIf */

#endif /* CANTP_H */
