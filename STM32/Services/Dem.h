/**
 * @file    Dem.h
 * @brief   Diagnostic Event Manager (AUTOSAR Dem, simplified):
 *          - counter based debounce: 3 x PREFAILED -> FAILED, 3 x PREPASSED -> PASSED
 *          - UDS DTC status byte (bits 0..6), 1 persistent record per event (NvM block)
 *          - record: status, occurrence, first/last timestamp, freeze frame (first failure)
 *          - PASSED -> FAILED: occurrence++, freeze frame (only once), ask the ESP32 for the
 *            time (callout), wait max 100 ms, then ONE NvM write.
 *            No answer / not synchronised -> timestamp 0xFFFFFFFF ("unknown").
 *          50_DTC_STORAGE_2KB.md
 */
#ifndef DEM_H
#define DEM_H

#include "Std_Types.h"

typedef uint8 Dem_EventIdType;
typedef enum {
    DEM_EVENT_STATUS_PASSED = 0,
    DEM_EVENT_STATUS_FAILED,
    DEM_EVENT_STATUS_PREPASSED,
    DEM_EVENT_STATUS_PREFAILED
} Dem_EventStatusType;

/* UDS DTC status bits (ISO 14229-1) */
#define DEM_UDS_STATUS_TF       0x01u   /* testFailed                         */
#define DEM_UDS_STATUS_TFTOC    0x02u   /* testFailedThisOperationCycle       */
#define DEM_UDS_STATUS_PDTC     0x04u   /* pendingDTC                         */
#define DEM_UDS_STATUS_CDTC     0x08u   /* confirmedDTC                       */
#define DEM_UDS_STATUS_TNCSLC   0x10u   /* testNotCompletedSinceLastClear     */
#define DEM_UDS_STATUS_TFSLC    0x20u   /* testFailedSinceLastClear           */
#define DEM_UDS_STATUS_TNCTOC   0x40u   /* testNotCompletedThisOperationCycle */
#define DEM_STATUS_AVAILABILITY_MASK 0x7Fu

#define DEM_DEBOUNCE_LIMIT      3
#define DEM_TIME_WAIT_MS        100u
#define DEM_TIMESTAMP_INVALID   0xFFFFFFFFu
#define DEM_FF_SIZE             12u
#define DEM_OCC_MAX             255u

/* Persistent part of an event (24 bytes = one NvM block) */
typedef struct {
    uint8  status;
    uint8  occurrence;
    uint8  ffValid;
    uint8  reserved;
    uint32 firstTs;
    uint32 lastTs;
    uint8  ff[DEM_FF_SIZE];
} Dem_EventRecordType;

typedef void (*Dem_FreezeFrameFncType)(uint8 *ff);    /* DEM_FF_SIZE bytes */
typedef void (*Dem_RequestTimeFncType)(void);

typedef struct {
    uint32 dtc;                    /* 3-byte UDS DTC */
} Dem_EventCfgType;

/* Config/Dem_Cfg.c */
extern const Dem_EventCfgType       Dem_EventCfg[];
extern const uint8                  Dem_NumEvents;
extern const Dem_FreezeFrameFncType Dem_FreezeFrameFnc;
extern const Dem_RequestTimeFncType Dem_RequestTimeFnc;

void           Dem_Init(void);                                         /* after NvM_Init */
void           Dem_MainFunction(void);                                 /* 10 ms          */
Std_ReturnType Dem_SetEventStatus(Dem_EventIdType id, Dem_EventStatusType st);
void           Dem_TimeSyncIndication(uint32 unixTime, boolean valid); /* via Com / RTE  */

/* Dcm interface */
uint8          Dem_GetNumberOfEvents(void);
Std_ReturnType Dem_GetEventRecord(uint8 index, uint32 *dtc, Dem_EventRecordType *rec);
sint16         Dem_FindDtc(uint32 dtc);                                /* -1 if unknown  */
Std_ReturnType Dem_ClearAllDTC(void);
boolean        Dem_AnyTestFailed(void);
boolean        Dem_GetEventFailed(Dem_EventIdType id);              /* testFailed bit of one event */
uint8          Dem_GetConfirmedCount(void);
boolean        Dem_IsWaitingForTime(void);

#endif /* DEM_H */
