#include "Com.h"
#include "Gpt.h"
#include "SchM.h"
#include <string.h>

typedef struct {
    uint8   data[8];
    uint32  rxTime;
    uint32  count;
    boolean received;
} Com_RxIPduType;

static Com_RxIPduType com_rx[COM_NUM_RX_IPDUS];

void Com_Init(void)
{
    SchM_Enter(SCHM_EA_COM);
    memset(com_rx, 0, sizeof(com_rx));
    SchM_Exit(SCHM_EA_COM);
}

void Com_RxIndication(PduIdType rxPduId, const PduInfoType *info)
{
    if ((rxPduId >= COM_NUM_RX_IPDUS) || (info == NULL_PTR) || (info->SduLength < 8u)) { return; }
    uint32 now = Gpt_GetTickMs();
    SchM_Enter(SCHM_EA_COM);
    memcpy(com_rx[rxPduId].data, info->SduDataPtr, 8u);
    com_rx[rxPduId].rxTime = now;
    com_rx[rxPduId].count++;
    com_rx[rxPduId].received = TRUE;
    SchM_Exit(SCHM_EA_COM);
}

uint8 Com_ReceiveSignal(Com_SignalIdType signalId, void *dst)
{
    if ((signalId >= COM_NUM_SIGNALS) || (dst == NULL_PTR)) { return E_NOT_OK; }
    const Com_SignalCfgType *s = &Com_SignalCfg[signalId];
    if (s->ipdu >= COM_NUM_RX_IPDUS) { return E_NOT_OK; }
    uint8 b[4];
    boolean rec;
    SchM_Enter(SCHM_EA_COM);
    rec = com_rx[s->ipdu].received;
    memcpy(b, &com_rx[s->ipdu].data[s->startByte], s->size);
    SchM_Exit(SCHM_EA_COM);
    switch (s->size) {
    case 1u: *(uint8 *)dst  = b[0]; break;
    case 2u: *(uint16 *)dst = (uint16)(((uint16)b[0] << 8) | b[1]); break;
    case 4u: *(uint32 *)dst = ((uint32)b[0] << 24) | ((uint32)b[1] << 16) | ((uint32)b[2] << 8) | b[3]; break;
    default: return E_NOT_OK;
    }
    return (rec == TRUE) ? E_OK : COM_SERVICE_NOT_AVAILABLE;
}

boolean Com_GetIPduAge(PduIdType rxPduId, uint32 *ageMs)
{
    if (rxPduId >= COM_NUM_RX_IPDUS) { return FALSE; }
    uint32 now = Gpt_GetTickMs();
    SchM_Enter(SCHM_EA_COM);
    boolean rec = com_rx[rxPduId].received;
    uint32 t = com_rx[rxPduId].rxTime;
    SchM_Exit(SCHM_EA_COM);
    *ageMs = (uint32)(now - t);
    return rec;
}

uint32 Com_GetRxCount(PduIdType rxPduId)
{
    return (rxPduId < COM_NUM_RX_IPDUS) ? com_rx[rxPduId].count : 0u;
}
