/**
 * @file    Tst_Uds.c
 * @brief   [TEST ONLY] UDS client, see Tst_Uds.h.
 */
#include "Tst_Uds.h"
#include "CanIf.h"
#include "Gpt.h"
#include "Lib.h"

#define TST_PENDING_TIMEOUT_MS  5500u      /* P2* + margin */
#define TST_N_TIMEOUT_MS        1000u

typedef enum { ST_IDLE = 0, ST_SEND_FIRST, ST_WAIT_FC, ST_SEND_CF, ST_WAIT_RESP, ST_RX_CF, ST_END } Tst_StateType;

static Tst_StateType     st;
static Tst_UdsStatusType status;
static uint8   reqBuf[TST_UDS_BUF_SIZE];
static uint16  reqLen;
static boolean reqFunc;
static uint8   resBuf[TST_UDS_BUF_SIZE];
static uint16  resLen, resExp;
static uint8   rxSn, txSn, ecuStMin, pendingCnt;
static uint16  txOff;
static uint32  tRef, tLastCf, timeout;

static Std_ReturnType Tst_Send(const uint8 *f, boolean functional)
{
    PduInfoType info;
    info.SduDataPtr = (uint8 *)f;
    info.SduLength  = 8u;
    return CanIf_Transmit((functional == TRUE) ? CANIF_TX_TESTER_FUNC : CANIF_TX_TESTER_PHYS, &info);
}

static void Tst_End(Tst_UdsStatusType s)
{
    status = s;
    st = ST_END;
}

void Tst_Uds_Init(void)
{
    st = ST_IDLE;
    status = TST_UDS_IDLE;
}

Std_ReturnType Tst_Uds_Request(const uint8 *req, uint16 len, boolean functional, uint32 timeoutMs)
{
    if ((len == 0u) || (len > TST_UDS_BUF_SIZE) || ((functional == TRUE) && (len > 7u))) { return E_NOT_OK; }
    Lib_MemCopy(reqBuf, req, len);
    reqLen  = len;
    reqFunc = functional;
    timeout = timeoutMs;
    resLen  = 0u;
    pendingCnt = 0u;
    status  = TST_UDS_BUSY;
    st      = ST_SEND_FIRST;
    return E_OK;
}

Tst_UdsStatusType Tst_Uds_GetStatus(void)          { return status; }
const uint8      *Tst_Uds_GetResponse(uint16 *len) { *len = resLen; return resBuf; }
uint8             Tst_Uds_GetPendingCount(void)    { return pendingCnt; }

void Tst_Uds_RxIndication(PduIdType rxPduId, const PduInfoType *info)
{
    const uint8 *d = info->SduDataPtr;
    uint8 pci;
    (void)rxPduId;
    if (info->SduLength < 8u) { return; }
    pci = (uint8)(d[0] >> 4);

    if ((st == ST_WAIT_FC) && (pci == 3u)) {
        uint8 fs = (uint8)(d[0] & 0x0Fu);
        if (fs == 0u) {
            ecuStMin = (d[2] <= 0x7Fu) ? d[2] : 1u;
            tLastCf  = Gpt_GetTickMs() - ecuStMin - 1u;
            st = ST_SEND_CF;
        } else if (fs == 1u) {
            tRef = Gpt_GetTickMs();                       /* WAIT */
        } else {
            Tst_End(TST_UDS_ERROR);                       /* overflow */
        }
        return;
    }
    if ((st != ST_WAIT_RESP) && (st != ST_RX_CF)) { return; }

    if (pci == 0u) {
        uint8 n = (uint8)(d[0] & 0x0Fu);
        if ((n == 3u) && (d[1] == 0x7Fu) && (d[3] == 0x78u)) {   /* response pending */
            pendingCnt++;
            tRef = Gpt_GetTickMs();
            timeout = TST_PENDING_TIMEOUT_MS;
            return;
        }
        if ((n == 0u) || (n > 7u)) { Tst_End(TST_UDS_ERROR); return; }
        Lib_MemCopy(resBuf, &d[1], n);
        resLen = n;
        Tst_End(TST_UDS_DONE);
    } else if (pci == 1u) {
        static const uint8 fc[8] = { 0x30u, 0x00u, 0x00u, 0xCCu, 0xCCu, 0xCCu, 0xCCu, 0xCCu };
        resExp = (uint16)(((uint16)(d[0] & 0x0Fu) << 8) | d[1]);
        if (resExp > TST_UDS_BUF_SIZE) { Tst_End(TST_UDS_ERROR); return; }
        Lib_MemCopy(resBuf, &d[2], 6u);
        resLen = 6u;
        rxSn   = 1u;
        st     = ST_RX_CF;
        tRef   = Gpt_GetTickMs();
        (void)Tst_Send(fc, FALSE);
    } else if ((pci == 2u) && (st == ST_RX_CF)) {
        uint16 n = (uint16)(resExp - resLen);
        if ((d[0] & 0x0Fu) != rxSn) { Tst_End(TST_UDS_ERROR); return; }
        if (n > 7u) { n = 7u; }
        Lib_MemCopy(&resBuf[resLen], &d[1], n);
        resLen = (uint16)(resLen + n);
        rxSn   = (uint8)((rxSn + 1u) & 0x0Fu);
        tRef   = Gpt_GetTickMs();
        if (resLen >= resExp) { Tst_End(TST_UDS_DONE); }
    } else {
        /* ignore */
    }
}

void Tst_Uds_MainFunction(void)
{
    uint32 now = Gpt_GetTickMs();
    uint8 f[8];

    switch (st) {
    case ST_SEND_FIRST:
        Lib_MemSet(f, 0xCCu, 8u);
        if (reqLen <= 7u) {
            f[0] = (uint8)reqLen;
            Lib_MemCopy(&f[1], reqBuf, reqLen);
        } else {
            f[0] = (uint8)(0x10u | (reqLen >> 8));
            f[1] = (uint8)reqLen;
            Lib_MemCopy(&f[2], reqBuf, 6u);
        }
        if (Tst_Send(f, reqFunc) == E_OK) {
            txOff = (reqLen <= 7u) ? reqLen : 6u;
            txSn  = 1u;
            st    = (reqLen <= 7u) ? ST_WAIT_RESP : ST_WAIT_FC;
            tRef  = now;
        }
        break;

    case ST_SEND_CF:
        if (Lib_Elapsed(now, tLastCf) > ecuStMin) {       /* strictly greater: tick granularity */
            uint16 n = (uint16)(reqLen - txOff);
            if (n > 7u) { n = 7u; }
            Lib_MemSet(f, 0xCCu, 8u);
            f[0] = (uint8)(0x20u | txSn);
            Lib_MemCopy(&f[1], &reqBuf[txOff], n);
            if (Tst_Send(f, FALSE) == E_OK) {
                txOff = (uint16)(txOff + n);
                txSn  = (uint8)((txSn + 1u) & 0x0Fu);
                tLastCf = now;
                if (txOff >= reqLen) { st = ST_WAIT_RESP; tRef = now; }
            }
        }
        break;

    case ST_WAIT_RESP:
        if (Lib_Elapsed(now, tRef) > timeout) { Tst_End(TST_UDS_TIMEOUT); }
        break;

    case ST_WAIT_FC:
    case ST_RX_CF:
        if (Lib_Elapsed(now, tRef) > TST_N_TIMEOUT_MS) { Tst_End(TST_UDS_TIMEOUT); }
        break;

    default:
        break;
    }
}
