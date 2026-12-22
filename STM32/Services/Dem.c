/**
 * @file    Dem.c
 */
#include "Dem.h"
#include "NvM.h"
#include "Gpt.h"
#include "Lib.h"

#define DEM_MAX_EVENTS  NVM_NUM_BLOCKS

typedef char Dem_RecSizeCheck[(sizeof(Dem_EventRecordType) == 24u) ? 1 : -1];

typedef struct {
    Dem_EventRecordType rec;        /* RAM mirror of the NvM block */
    sint8               debounce;
    boolean             storePending;
} Dem_EventStateType;

static Dem_EventStateType dem_ev[DEM_MAX_EVENTS];
static boolean dem_timeReqActive;
static uint32  dem_timeReqStart;
static boolean dem_timeRxFlag;      /* set by Dem_TimeSyncIndication, consumed in main */
static uint32  dem_timeRxValue;
static boolean dem_timeRxValid;

static void Dem_DefaultRecord(Dem_EventRecordType *r)
{
    Lib_MemSet(r, 0xFFu, sizeof(*r));
    r->status     = (uint8)(DEM_UDS_STATUS_TNCSLC | DEM_UDS_STATUS_TNCTOC);
    r->occurrence = 0u;
    r->ffValid    = 0u;
    r->firstTs    = DEM_TIMESTAMP_INVALID;
    r->lastTs     = DEM_TIMESTAMP_INVALID;
}

static void Dem_FlushPending(uint32 ts)
{
    uint8 i;
    for (i = 0u; i < Dem_NumEvents; i++) {
        Dem_EventStateType *e = &dem_ev[i];
        if (e->storePending == TRUE) {
            if (e->rec.occurrence == 1u) { e->rec.firstTs = ts; }       /* first failure ever */
            e->rec.lastTs = ts;
            (void)NvM_WriteBlock(NVM_BLOCK_DEM_EVENT(i), (const uint8 *)&e->rec);
            e->storePending = FALSE;
        }
    }
    dem_timeReqActive = FALSE;
}

static void Dem_ProcessFailed(uint8 i)
{
    Dem_EventStateType *e = &dem_ev[i];
    if ((e->rec.status & DEM_UDS_STATUS_TF) != 0u) { return; }        /* already failed */

    e->rec.status |= (uint8)(DEM_UDS_STATUS_TF | DEM_UDS_STATUS_TFTOC | DEM_UDS_STATUS_PDTC |
                             DEM_UDS_STATUS_CDTC | DEM_UDS_STATUS_TFSLC);
    e->rec.status &= (uint8)~(DEM_UDS_STATUS_TNCSLC | DEM_UDS_STATUS_TNCTOC);
    if (e->rec.occurrence < DEM_OCC_MAX) { e->rec.occurrence++; }
    if (e->rec.ffValid != 1u) {                                       /* freeze frame only once */
        if (Dem_FreezeFrameFnc != NULL_PTR) { Dem_FreezeFrameFnc(e->rec.ff); }
        e->rec.ffValid = 1u;
    }
    e->storePending = TRUE;
    if (dem_timeReqActive == FALSE) {
        dem_timeReqActive = TRUE;
        dem_timeRxFlag    = FALSE;
        dem_timeReqStart  = Gpt_GetTickMs();
        if (Dem_RequestTimeFnc != NULL_PTR) { Dem_RequestTimeFnc(); }
    }
}

static void Dem_ProcessPassed(uint8 i)
{
    Dem_EventRecordType *r = &dem_ev[i].rec;
    /* RAM only: the NV record keeps CDTC / TFSLC; TF is cleared at every start anyway */
    r->status &= (uint8)~(DEM_UDS_STATUS_TF | DEM_UDS_STATUS_TNCSLC | DEM_UDS_STATUS_TNCTOC);
}

/* ------------------------------------------------------------------ API */
void Dem_Init(void)
{
    uint8 i;
    dem_timeReqActive = FALSE;
    dem_timeRxFlag = FALSE;
    for (i = 0u; (i < Dem_NumEvents) && (i < DEM_MAX_EVENTS); i++) {
        Dem_EventStateType *e = &dem_ev[i];
        e->debounce = 0;
        e->storePending = FALSE;
        if (NvM_ReadBlock(NVM_BLOCK_DEM_EVENT(i), (uint8 *)&e->rec) == E_OK) {
            /* new operation cycle */
            e->rec.status &= (uint8)~(DEM_UDS_STATUS_TF | DEM_UDS_STATUS_TFTOC);
            e->rec.status |= DEM_UDS_STATUS_TNCTOC;
        } else {
            Dem_DefaultRecord(&e->rec);
        }
    }
}

Std_ReturnType Dem_SetEventStatus(Dem_EventIdType id, Dem_EventStatusType st)
{
    Dem_EventStateType *e;
    if (id >= Dem_NumEvents) { return E_NOT_OK; }
    e = &dem_ev[id];

    switch (st) {
    case DEM_EVENT_STATUS_PREFAILED:
        if (e->debounce < 0) { e->debounce = 0; }
        if (e->debounce < DEM_DEBOUNCE_LIMIT) { e->debounce++; }
        if (e->debounce >= DEM_DEBOUNCE_LIMIT) { Dem_ProcessFailed(id); }
        break;
    case DEM_EVENT_STATUS_PREPASSED:
        if (e->debounce > 0) { e->debounce = 0; }
        if (e->debounce > -DEM_DEBOUNCE_LIMIT) { e->debounce--; }
        if (e->debounce <= -DEM_DEBOUNCE_LIMIT) { Dem_ProcessPassed(id); }
        break;
    case DEM_EVENT_STATUS_FAILED:
        e->debounce = DEM_DEBOUNCE_LIMIT;
        Dem_ProcessFailed(id);
        break;
    default:
        e->debounce = -DEM_DEBOUNCE_LIMIT;
        Dem_ProcessPassed(id);
        break;
    }
    return E_OK;
}

void Dem_TimeSyncIndication(uint32 unixTime, boolean valid)
{
    if (dem_timeReqActive == TRUE) {               /* flash write is done in Dem_MainFunction */
        dem_timeRxValue = unixTime;
        dem_timeRxValid = valid;
        dem_timeRxFlag  = TRUE;
    }
}

void Dem_MainFunction(void)
{
    if (dem_timeReqActive == FALSE) { return; }
    if (dem_timeRxFlag == TRUE) {
        dem_timeRxFlag = FALSE;
        Dem_FlushPending((dem_timeRxValid == TRUE) ? dem_timeRxValue : DEM_TIMESTAMP_INVALID);
    } else if (Lib_Elapsed(Gpt_GetTickMs(), dem_timeReqStart) >= DEM_TIME_WAIT_MS) {
        Dem_FlushPending(DEM_TIMESTAMP_INVALID);
    } else {
        /* still waiting */
    }
}

uint8 Dem_GetNumberOfEvents(void) { return Dem_NumEvents; }

Std_ReturnType Dem_GetEventRecord(uint8 index, uint32 *dtc, Dem_EventRecordType *rec)
{
    if (index >= Dem_NumEvents) { return E_NOT_OK; }
    *dtc = Dem_EventCfg[index].dtc;
    *rec = dem_ev[index].rec;
    return E_OK;
}

sint16 Dem_FindDtc(uint32 dtc)
{
    uint8 i;
    for (i = 0u; i < Dem_NumEvents; i++) {
        if (Dem_EventCfg[i].dtc == dtc) { return (sint16)i; }
    }
    return -1;
}

Std_ReturnType Dem_ClearAllDTC(void)
{
    uint8 i;
    Std_ReturnType ret = NvM_EraseAll();
    for (i = 0u; i < Dem_NumEvents; i++) {
        Dem_DefaultRecord(&dem_ev[i].rec);
        dem_ev[i].debounce = 0;
        dem_ev[i].storePending = FALSE;
    }
    dem_timeReqActive = FALSE;
    return ret;
}

boolean Dem_GetEventFailed(Dem_EventIdType id)
{
    return ((id < Dem_NumEvents) && ((dem_ev[id].rec.status & DEM_UDS_STATUS_TF) != 0u)) ? TRUE : FALSE;
}

boolean Dem_AnyTestFailed(void)
{
    uint8 i;
    for (i = 0u; i < Dem_NumEvents; i++) {
        if ((dem_ev[i].rec.status & DEM_UDS_STATUS_TF) != 0u) { return TRUE; }
    }
    return FALSE;
}

uint8 Dem_GetConfirmedCount(void)
{
    uint8 i, n = 0u;
    for (i = 0u; i < Dem_NumEvents; i++) {
        if ((dem_ev[i].rec.status & DEM_UDS_STATUS_CDTC) != 0u) { n++; }
    }
    return n;
}

boolean Dem_IsWaitingForTime(void) { return dem_timeReqActive; }
