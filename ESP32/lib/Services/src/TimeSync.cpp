#include "TimeSync.h"
#include "CanIf.h"
#include "StbM.h"
#include "SchM.h"
#include <string.h>

static uint32 ts_answers = 0u;

void TimeSync_Init(void) { ts_answers = 0u; }

void TimeSync_RxIndication(PduIdType ecu, const PduInfoType *info)
{
    uint8 f[8];
    uint32 t = 0u;
    boolean synced = FALSE;
    PduInfoType tx;
    (void)ecu;
    if ((info == NULL_PTR) || (info->SduLength < 1u) || (info->SduDataPtr[0] != 0x01u)) { return; }
    (void)StbM_GetCurrentTime(&t, &synced);
    memset(f, 0, sizeof(f));
    f[0] = (uint8)(t >> 24); f[1] = (uint8)(t >> 16); f[2] = (uint8)(t >> 8); f[3] = (uint8)t;
    f[4] = (synced == TRUE) ? 1u : 0u;
    tx.SduDataPtr = f;
    tx.SduLength  = 8u;
    if (CanIf_Transmit(CANIF_TX_TIME_SYNC, &tx) == E_OK) {     /* answered in the RX context: < 100 ms */
        SchM_Enter(SCHM_EA_TIMESYNC); ts_answers++; SchM_Exit(SCHM_EA_TIMESYNC);
    }
}

uint32 TimeSync_GetAnswerCount(void) { return ts_answers; }
