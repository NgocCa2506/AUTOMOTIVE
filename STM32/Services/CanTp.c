/**
 * @file    CanTp.c
 * @brief   ISO-TP implementation: SF / FF / CF / FC.
 */
#include "CanTp.h"
#include "CanIf.h"
#include "PduR_CanTp.h"
#include "Gpt.h"
#include "Lib.h"

#define PCI_SF  0x0u
#define PCI_FF  0x1u
#define PCI_CF  0x2u
#define PCI_FC  0x3u

#define FS_CTS    0u
#define FS_WAIT   1u
#define FS_OVFLW  2u

typedef enum { RX_IDLE = 0, RX_WAIT_CF } CanTp_RxStateType;
typedef enum { TX_IDLE = 0, TX_WAIT_FC, TX_SEND_CF, TX_WAIT_LAST_CONF } CanTp_TxStateType;

/* Confirmations arrive in send order (bxCAN TXFP = 1) */
typedef enum { CONF_DATA = 0, CONF_FC } CanTp_ConfKindType;
#define CONF_Q_SIZE 4u

static struct {
    CanTp_RxStateType state;
    uint8             buf[CANTP_BUF_SIZE];
    uint16            expectedLen;
    uint16            rcvLen;
    uint8             nextSn;
    uint32            timer;
} rx;

static struct {
    CanTp_TxStateType state;
    const uint8      *data;
    uint16            len;
    uint16            offset;
    uint8             sn;
    uint8             bs;
    uint8             bsCnt;
    uint8             stMin;
    uint32            timer;        /* N_Bs / N_As supervision */
    uint32            lastCfTime;
    boolean           dataOutstanding;
    uint8             frame[8];
    boolean           framePending; /* built but CAN busy -> retry */
} tx;

static uint8   fcFrame[8];
static boolean fcPending;

static CanTp_ConfKindType confQ[CONF_Q_SIZE];
static uint8 confHead, confCount;

/* ------------------------------------------------------------ helpers */
static void CanTp_ConfPush(CanTp_ConfKindType k)
{
    if (confCount < CONF_Q_SIZE) {
        confQ[(uint8)((confHead + confCount) % CONF_Q_SIZE)] = k;
        confCount++;
    }
}

static Std_ReturnType CanTp_SendRaw(const uint8 *frame, CanTp_ConfKindType kind)
{
    PduInfoType info;
    info.SduDataPtr = (uint8 *)frame;
    info.SduLength  = 8u;
    if (CanIf_Transmit(CANIF_TX_DIAG_RESP, &info) == E_OK) {
        CanTp_ConfPush(kind);
        return E_OK;
    }
    return E_NOT_OK;
}

static void CanTp_SendFc(uint8 fs)
{
    Lib_MemSet(fcFrame, CANTP_PADDING, 8u);
    fcFrame[0] = (uint8)((PCI_FC << 4) | fs);
    fcFrame[1] = CANTP_FC_BS;
    fcFrame[2] = CANTP_FC_STMIN;
    fcPending = (CanTp_SendRaw(fcFrame, CONF_FC) == E_OK) ? FALSE : TRUE;
}

static void CanTp_SendData(void)
{
    tx.timer = Gpt_GetTickMs();            /* N_As starts */
    if (CanTp_SendRaw(tx.frame, CONF_DATA) == E_OK) {
        tx.framePending    = FALSE;
        tx.dataOutstanding = TRUE;
    } else {
        tx.framePending = TRUE;
    }
}

static uint8 CanTp_DecodeStMin(uint8 raw)
{
    if (raw <= 0x7Fu) { return raw; }
    if ((raw >= 0xF1u) && (raw <= 0xF9u)) { return 1u; }   /* 100..900 us -> 1 ms */
    return 0x7Fu;
}

static void CanTp_TxFinish(Std_ReturnType result)
{
    tx.state = TX_IDLE;
    tx.framePending = FALSE;
    tx.dataOutstanding = FALSE;
    PduR_CanTpTxConfirmation(CANTP_TX_DIAG, result);
}

static void CanTp_BuildNextCf(void)
{
    uint16 n = (uint16)(tx.len - tx.offset);
    if (n > 7u) { n = 7u; }
    Lib_MemSet(tx.frame, CANTP_PADDING, 8u);
    tx.frame[0] = (uint8)((PCI_CF << 4) | tx.sn);
    Lib_MemCopy(&tx.frame[1], &tx.data[tx.offset], n);
    tx.offset = (uint16)(tx.offset + n);
    tx.sn = (uint8)((tx.sn + 1u) & 0x0Fu);
}

static void CanTp_Indicate(PduIdType rxId, uint8 *data, uint16 len)
{
    PduInfoType sdu;
    sdu.SduDataPtr = data;
    sdu.SduLength  = len;
    PduR_CanTpRxIndication(rxId, &sdu);
}

/* ------------------------------------------------------------------ API */
void CanTp_Init(void)
{
    Lib_MemSet(&rx, 0u, sizeof(rx));
    Lib_MemSet(&tx, 0u, sizeof(tx));
    fcPending = FALSE;
    confHead = 0u;
    confCount = 0u;
}

Std_ReturnType CanTp_Transmit(PduIdType txSduId, const PduInfoType *info)
{
    const uint8 *data;
    PduLengthType len;
    (void)txSduId;
    if (info == NULL_PTR) { return E_NOT_OK; }
    data = info->SduDataPtr;
    len  = info->SduLength;
    if ((tx.state != TX_IDLE) || (len == 0u) || (len > 4095u)) { return E_NOT_OK; }

    tx.data = data;
    tx.len  = len;
    Lib_MemSet(tx.frame, CANTP_PADDING, 8u);
    if (len <= 7u) {
        tx.frame[0] = (uint8)len;
        Lib_MemCopy(&tx.frame[1], data, len);
        tx.offset = len;
        tx.state  = TX_WAIT_LAST_CONF;
    } else {
        tx.frame[0] = (uint8)((PCI_FF << 4) | ((len >> 8) & 0x0Fu));
        tx.frame[1] = (uint8)len;
        Lib_MemCopy(&tx.frame[2], data, 6u);
        tx.offset = 6u;
        tx.sn     = 1u;
        tx.state  = TX_WAIT_FC;
    }
    CanTp_SendData();
    return E_OK;
}

void CanTp_RxIndication(PduIdType rxPduId, const PduInfoType *info)
{
    const uint8 *data = info->SduDataPtr;
    uint8 dlc = (uint8)info->SduLength;
    uint8 pci;
    if (dlc == 0u) { return; }
    pci = (uint8)(data[0] >> 4);

    if ((rxPduId == CANTP_RX_FUNC) && (pci != PCI_SF)) { return; }   /* functional: SF only */

    switch (pci) {
    case PCI_SF: {
        uint8 len = (uint8)(data[0] & 0x0Fu);
        if ((len == 0u) || (len > 7u) || (len > (uint8)(dlc - 1u))) { break; }
        rx.state = RX_IDLE;                                   /* SF aborts running reception */
        CanTp_Indicate(rxPduId, (uint8 *)&data[1], len);
        break;
    }
    case PCI_FF: {
        uint16 len;
        if (dlc < 8u) { break; }
        len = (uint16)(((uint16)(data[0] & 0x0Fu) << 8) | data[1]);
        if (len < 8u) { break; }
        if (len > CANTP_BUF_SIZE) { CanTp_SendFc(FS_OVFLW); rx.state = RX_IDLE; break; }
        Lib_MemCopy(rx.buf, &data[2], 6u);
        rx.expectedLen = len;
        rx.rcvLen = 6u;
        rx.nextSn = 1u;
        rx.state  = RX_WAIT_CF;
        rx.timer  = Gpt_GetTickMs();
        CanTp_SendFc(FS_CTS);
        break;
    }
    case PCI_CF: {
        uint16 n;
        if (rx.state != RX_WAIT_CF) { break; }
        if ((data[0] & 0x0Fu) != rx.nextSn) { rx.state = RX_IDLE; break; }   /* wrong SN -> abort */
        n = (uint16)(rx.expectedLen - rx.rcvLen);
        if (n > 7u) { n = 7u; }
        if (n > (uint16)(dlc - 1u)) { rx.state = RX_IDLE; break; }
        Lib_MemCopy(&rx.buf[rx.rcvLen], &data[1], n);
        rx.rcvLen = (uint16)(rx.rcvLen + n);
        rx.nextSn = (uint8)((rx.nextSn + 1u) & 0x0Fu);
        rx.timer  = Gpt_GetTickMs();
        if (rx.rcvLen >= rx.expectedLen) {
            rx.state = RX_IDLE;
            CanTp_Indicate(CANTP_RX_PHYS, rx.buf, rx.expectedLen);
        }
        break;
    }
    case PCI_FC: {
        uint8 fs = (uint8)(data[0] & 0x0Fu);
        if ((tx.state != TX_WAIT_FC) || (dlc < 3u)) { break; }
        if (fs == FS_CTS) {
            tx.bs    = data[1];
            tx.bsCnt = data[1];
            tx.stMin = CanTp_DecodeStMin(data[2]);
            tx.lastCfTime = Gpt_GetTickMs() - tx.stMin;   /* first CF immediately */
            tx.state = TX_SEND_CF;
        } else if (fs == FS_WAIT) {
            tx.timer = Gpt_GetTickMs();
        } else {
            CanTp_TxFinish(E_NOT_OK);                     /* overflow / invalid */
        }
        break;
    }
    default:
        break;
    }
}

void CanTp_TxConfirmation(PduIdType txPduId, Std_ReturnType result)
{
    CanTp_ConfKindType kind;
    (void)txPduId;
    (void)result;
    if (confCount == 0u) { return; }
    kind = confQ[confHead];
    confHead = (uint8)((confHead + 1u) % CONF_Q_SIZE);
    confCount--;

    if (kind != CONF_DATA) { return; }
    tx.dataOutstanding = FALSE;

    if (tx.state == TX_WAIT_LAST_CONF) {
        CanTp_TxFinish(E_OK);
    } else if (tx.state == TX_WAIT_FC) {
        tx.timer = Gpt_GetTickMs();                       /* N_Bs starts after FF / last CF of block */
    } else {
        /* TX_SEND_CF: next CF is sent from the main function */
    }
}

void CanTp_MainFunction(void)
{
    uint32 now = Gpt_GetTickMs();

    /* Retry frames that found no free mailbox */
    if (fcPending == TRUE) {
        fcPending = (CanTp_SendRaw(fcFrame, CONF_FC) == E_OK) ? FALSE : TRUE;
    }
    if ((tx.state != TX_IDLE) && (tx.framePending == TRUE)) {
        CanTp_SendData();
    }

    /* RX: N_Cr */
    if ((rx.state == RX_WAIT_CF) && (Lib_Elapsed(now, rx.timer) > CANTP_TIMEOUT_MS)) {
        rx.state = RX_IDLE;
    }

    /* TX */
    switch (tx.state) {
    case TX_SEND_CF:
        if ((tx.dataOutstanding == FALSE) && (tx.framePending == FALSE) &&
            (Lib_Elapsed(now, tx.lastCfTime) >= tx.stMin)) {
            CanTp_BuildNextCf();
            tx.lastCfTime = now;
            if (tx.offset >= tx.len) {
                tx.state = TX_WAIT_LAST_CONF;
            } else if (tx.bs != 0u) {
                tx.bsCnt--;
                if (tx.bsCnt == 0u) { tx.state = TX_WAIT_FC; }
            } else {
                /* continue */
            }
            CanTp_SendData();
        } else if ((tx.dataOutstanding == TRUE) && (Lib_Elapsed(now, tx.timer) > CANTP_TIMEOUT_MS)) {
            CanTp_TxFinish(E_NOT_OK);                     /* N_As */
        } else {
            /* wait */
        }
        break;
    case TX_WAIT_FC:
    case TX_WAIT_LAST_CONF:
        if (Lib_Elapsed(now, tx.timer) > CANTP_TIMEOUT_MS) {
            CanTp_TxFinish(E_NOT_OK);                     /* N_Bs / N_As */
        }
        break;
    default:
        break;
    }
}
