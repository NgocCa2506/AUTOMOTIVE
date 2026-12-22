/**
 * @file    PduR.c
 * @brief   PDU Router - static routing table (diag only; Com talks to CanIf directly
 *          in this simplified stack, see Com.c):
 *          CanTp RX_PHYS/RX_FUNC -> Dcm RX_PHYS/RX_FUNC
 *          Dcm TX_DIAG           -> CanTp TX_DIAG
 */
#include "PduR_CanTp.h"
#include "PduR_Dcm.h"
#include "CanTp.h"
#include "Dcm.h"

void PduR_CanTpRxIndication(PduIdType rxPduId, const PduInfoType *info)
{
    Dcm_RxIndication((rxPduId == CANTP_RX_FUNC) ? DCM_RX_FUNC : DCM_RX_PHYS, info);
}

void PduR_CanTpTxConfirmation(PduIdType txPduId, Std_ReturnType result)
{
    (void)txPduId;
    Dcm_TxConfirmation(DCM_TX_DIAG, result);
}

Std_ReturnType PduR_DcmTransmit(PduIdType txPduId, const PduInfoType *info)
{
    (void)txPduId;
    return CanTp_Transmit(CANTP_TX_DIAG, info);
}
