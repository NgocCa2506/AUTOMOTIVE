/**
 * @file    CanIf.c
 */
#include "CanIf.h"
#include "Can.h"
#include "Lib.h"

Std_ReturnType CanIf_Init(void)
{
    uint16 ids[CAN_MAX_RX_FILTER_IDS];
    uint8 i;
    if ((CanIf_NumRxPdus == 0u) || (CanIf_NumRxPdus > CAN_MAX_RX_FILTER_IDS)) { return E_NOT_OK; }
    for (i = 0u; i < CanIf_NumRxPdus; i++) {
        ids[i] = CanIf_RxPduCfg[i].canId;
    }
    return Can_Init(ids, CanIf_NumRxPdus);
}

Std_ReturnType CanIf_Transmit(PduIdType txPduId, const PduInfoType *info)
{
    uint8 frame[8];

    if ((txPduId >= CanIf_NumTxPdus) || (info == NULL_PTR) || (info->SduDataPtr == NULL_PTR) ||
        (info->SduLength > 8u)) {
        return E_NOT_OK;
    }
    Lib_MemSet(frame, 0u, 8u);
    Lib_MemCopy(frame, info->SduDataPtr, info->SduLength);
    return (Can_Write(txPduId, CanIf_TxPduCfg[txPduId].canId, (uint8)info->SduLength, frame) == CAN_OK)
           ? E_OK : E_NOT_OK;
}

/* Called by Can (Can_MainFunction_Read) */
void CanIf_RxIndication(uint16 canId, uint8 dlc, const uint8 *data)
{
    uint8 i;
    PduInfoType info;
    info.SduDataPtr = (uint8 *)data;
    info.SduLength  = dlc;
    for (i = 0u; i < CanIf_NumRxPdus; i++) {
        if (CanIf_RxPduCfg[i].canId == canId) {
            CanIf_RxPduCfg[i].rxIndication(CanIf_RxPduCfg[i].upperPduId, &info);
            break;
        }
    }
}

/* Called by Can (Can_MainFunction_Write) */
void CanIf_TxConfirmation(PduIdType txPduId)
{
    if ((txPduId < CanIf_NumTxPdus) && (CanIf_TxPduCfg[txPduId].txConfirmation != NULL_PTR)) {
        CanIf_TxPduCfg[txPduId].txConfirmation(CanIf_TxPduCfg[txPduId].upperPduId, E_OK);
    }
}
