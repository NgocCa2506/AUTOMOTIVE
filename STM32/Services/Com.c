/**
 * @file    Com.c
 */
#include "Com.h"
#include "CanIf.h"
#include "Gpt.h"
#include "Lib.h"

static uint8   com_buf[COM_NUM_IPDUS][8];
static boolean com_trigger[COM_NUM_IPDUS];
static uint32  com_lastTx;

static Std_ReturnType Com_SendIPdu(uint8 i)
{
    PduInfoType info;
    info.SduDataPtr = com_buf[i];
    info.SduLength  = 8u;
    return CanIf_Transmit(Com_IPduCfg[i].canIfTxPdu, &info);
}

void Com_Init(void)
{
    uint8 i;
    for (i = 0u; i < COM_NUM_IPDUS; i++) {
        Lib_MemSet(com_buf[i], Com_IPduCfg[i].initValue, 8u);
        com_trigger[i] = FALSE;
    }
    com_lastTx = Gpt_GetTickMs();
}

Std_ReturnType Com_SendSignal(Com_SignalIdType id, const void *data)
{
    const Com_SignalCfgType *s;
    uint8 *p;
    if ((id >= COM_NUM_SIGNALS) || (data == NULL_PTR)) { return E_NOT_OK; }
    s = &Com_SignalCfg[id];
    p = &com_buf[s->ipdu][s->startByte];
    switch (s->size) {
    case 1u: p[0] = *(const uint8 *)data;                break;
    case 2u: Lib_PutU16BE(p, *(const uint16 *)data);     break;
    case 4u: Lib_PutU32BE(p, *(const uint32 *)data);     break;
    default: return E_NOT_OK;
    }
    return E_OK;
}

Std_ReturnType Com_TriggerIPDUSend(uint8 ipdu)
{
    if ((ipdu >= COM_NUM_IPDUS) || (Com_IPduCfg[ipdu].enabled == FALSE)) { return E_NOT_OK; }
    if (Com_SendIPdu(ipdu) != E_OK) { com_trigger[ipdu] = TRUE; }    /* retry in main function */
    return E_OK;
}

const uint8 *Com_GetIPduBuffer(uint8 ipdu)
{
    return (ipdu < COM_NUM_IPDUS) ? com_buf[ipdu] : NULL_PTR;
}

void Com_MainFunctionTx(void)
{
    uint8 i;
    uint32 now = Gpt_GetTickMs();
    boolean period = (Lib_Elapsed(now, com_lastTx) >= COM_TX_PERIOD_MS) ? TRUE : FALSE;

    if (period == TRUE) { com_lastTx = now; }
    for (i = 0u; i < COM_NUM_IPDUS; i++) {
        if (Com_IPduCfg[i].enabled == FALSE) { continue; }
        if (com_trigger[i] == TRUE) {
            com_trigger[i] = (Com_SendIPdu(i) == E_OK) ? FALSE : TRUE;
        } else if ((period == TRUE) && (Com_IPduCfg[i].periodic == TRUE)) {
            (void)Com_SendIPdu(i);                                    /* no mailbox -> skip this period */
        } else {
            /* nothing */
        }
    }
}

void Com_RxIndication(PduIdType rxPduId, const PduInfoType *info)
{
    if ((rxPduId < COM_NUM_RX_IPDUS) && (Com_RxNotification[rxPduId] != NULL_PTR)) {
        Com_RxNotification[rxPduId](info->SduDataPtr, (uint8)info->SduLength);
    }
}
