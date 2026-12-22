/**
 * @file    Tst_TimeSrv.h
 * @brief   [TEST ONLY] Plays the ESP32 time source in the self-test (CAN loopback):
 *          answers a time request 0x6F0+n with 0x6F0 [unix time BE, synced flag].
 */
#ifndef TST_TIMESRV_H
#define TST_TIMESRV_H

#include "ComStack_Types.h"

#define TST_TIMESRV_DEFAULT_TIME   0x66000000u     /* 2024-03-23 */

void   Tst_TimeSrv_Init(void);
void   Tst_TimeSrv_Configure(boolean answer, uint32 unixTime, uint8 synced);
uint16 Tst_TimeSrv_GetRequestCount(void);
void   Tst_TimeSrv_MainFunction(void);                                   /* 1 ms */
void   Tst_TimeSrv_RxIndication(PduIdType rxPduId, const PduInfoType *info);

#endif /* TST_TIMESRV_H */
