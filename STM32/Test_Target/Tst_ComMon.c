/**
 * @file    Tst_ComMon.c
 * @brief   [TEST ONLY]
 */
#include "Tst_ComMon.h"
#include "Lib.h"

static uint16 mon_cnt[3];
static uint8  mon_last[3][8];

void Tst_ComMon_Reset(void)
{
    Lib_MemSet(mon_cnt, 0u, sizeof(mon_cnt));
}

uint16 Tst_ComMon_GetCount(uint8 slot)       { return (slot < 3u) ? mon_cnt[slot] : 0u; }
const uint8 *Tst_ComMon_GetLast(uint8 slot)  { return (slot < 3u) ? mon_last[slot] : mon_last[0]; }

void Tst_ComMon_RxIndication(PduIdType rxPduId, const PduInfoType *info)
{
    if ((rxPduId < 3u) && (info->SduLength == 8u)) {
        Lib_MemCopy(mon_last[rxPduId], info->SduDataPtr, 8u);
        if (mon_cnt[rxPduId] < 0xFFFFu) { mon_cnt[rxPduId]++; }
    }
}
