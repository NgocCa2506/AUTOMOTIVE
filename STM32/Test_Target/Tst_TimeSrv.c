/**
 * @file    Tst_TimeSrv.c
 * @brief   [TEST ONLY]
 */
#include "Tst_TimeSrv.h"
#include "CanIf.h"
#include "Lib.h"

static boolean ts_answer;
static uint32  ts_time;
static uint8   ts_synced;
static boolean ts_pending;
static uint16  ts_reqCount;

void Tst_TimeSrv_Init(void)
{
    Tst_TimeSrv_Configure(TRUE, TST_TIMESRV_DEFAULT_TIME, 1u);
    ts_pending = FALSE;
    ts_reqCount = 0u;
}

void Tst_TimeSrv_Configure(boolean answer, uint32 unixTime, uint8 synced)
{
    ts_answer = answer;
    ts_time   = unixTime;
    ts_synced = synced;
}

uint16 Tst_TimeSrv_GetRequestCount(void) { return ts_reqCount; }

void Tst_TimeSrv_RxIndication(PduIdType rxPduId, const PduInfoType *info)
{
    (void)rxPduId;
    if ((info->SduLength >= 1u) && (info->SduDataPtr[0] == 0x01u)) {
        ts_reqCount++;
        if (ts_answer == TRUE) { ts_pending = TRUE; }
    }
}

void Tst_TimeSrv_MainFunction(void)
{
    uint8 f[8];
    PduInfoType info;
    if (ts_pending == FALSE) { return; }
    Lib_MemSet(f, 0u, 8u);
    Lib_PutU32BE(f, ts_time);
    f[4] = ts_synced;
    info.SduDataPtr = f;
    info.SduLength  = 8u;
    if (CanIf_Transmit(CANIF_TX_TESTER_TIME, &info) == E_OK) { ts_pending = FALSE; }
}
