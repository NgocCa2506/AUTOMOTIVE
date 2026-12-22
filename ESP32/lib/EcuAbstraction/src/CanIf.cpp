#include "CanIf.h"
#include "Can.h"

static uint32 canif_unknown = 0u;

void CanIf_Init(void) { canif_unknown = 0u; }

Std_ReturnType CanIf_Transmit(PduIdType txPduId, const PduInfoType *info)
{
    if ((txPduId >= CANIF_NUM_TX_PDUS) || (info == NULL_PTR) || (info->SduLength > 8u)) { return E_NOT_OK; }
    return Can_Write(CanIf_TxPduCfg[txPduId].canId, (uint8)info->SduLength, info->SduDataPtr);
}

void CanIf_RxIndication(uint16 canId, uint8 dlc, const uint8 *data)
{
    for (uint8 i = 0u; i < CanIf_NumRxPdus; i++) {
        if (CanIf_RxPduCfg[i].canId == canId) {
            PduInfoType info;
            info.SduDataPtr = (uint8 *)data;
            info.SduLength  = dlc;
            CanIf_RxPduCfg[i].rxIndication(CanIf_RxPduCfg[i].upperPduId, &info);
            return;
        }
    }
    canif_unknown++;                          /* e.g. 0x7E0.. sent by another tester */
}

uint32 CanIf_GetUnknownRxCount(void) { return canif_unknown; }
