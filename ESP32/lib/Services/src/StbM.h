/**
 * @file    StbM.h
 * @brief   Synchronized Time-Base Manager (AUTOSAR StbM, simplified): one global time base
 *          (UTC seconds) synchronised by NTP over Wi-Fi.
 */
#ifndef STBM_H
#define STBM_H

#include "Std_Types.h"

void           StbM_Init(void);                                   /* after Wi-Fi */
Std_ReturnType StbM_GetCurrentTime(uint32 *unixSeconds, boolean *synchronised);

/* Phase 8: second time source = clock of the IVI PC (Qt sends it over USB-Serial).
 * Priority: NTP (Wi-Fi) > IVI clock > none. Lets the DTC / notification times work without Wi-Fi. */
typedef enum { STBM_SRC_NONE = 0, STBM_SRC_IVI, STBM_SRC_NTP } StbM_SourceType;
void            StbM_SetIviTime(uint32 unixSeconds);
StbM_SourceType StbM_GetSource(void);

#endif
