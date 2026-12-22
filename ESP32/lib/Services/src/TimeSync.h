/**
 * @file    TimeSync.h
 * @brief   [project-specific] time master for the DTC timestamps of the ECUs.
 *          An ECU sends 0x6F0+n [01] when it stores a DTC; the gateway answers 0x6F0
 *          [unix u32 BE][synchronised 1/0][0 0 0] (80_CAN_UDS_CONTRACT.md section 4).
 *          (AUTOSAR CanTSyn uses SYNC/FUP messages; this request/response protocol is simpler.)
 */
#ifndef TIMESYNC_H
#define TIMESYNC_H

#include "ComStack_Types.h"

void   TimeSync_Init(void);
void   TimeSync_RxIndication(PduIdType ecu, const PduInfoType *info);   /* from CanIf */
uint32 TimeSync_GetAnswerCount(void);

#endif
