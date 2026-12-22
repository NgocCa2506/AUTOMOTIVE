/**
 * @file    Tst_Uds.h
 * @brief   [project-specific, TEST ONLY] Minimal UDS client (ISO-TP) playing the ESP32 role.
 *          Sends to CANID_DIAG_PHYS_REQ(TST_TARGET) / 0x7DF, listens on CANID_DIAG_RESP(TST_TARGET).
 *          Handles SF/FF/CF/FC (honours the ECU's STmin) and NRC 0x78 (response pending).
 */
#ifndef TST_UDS_H
#define TST_UDS_H

#include "ComStack_Types.h"

#define TST_UDS_BUF_SIZE   300u

typedef enum {
    TST_UDS_IDLE = 0,
    TST_UDS_BUSY,
    TST_UDS_DONE,        /* final response received (positive or negative)  */
    TST_UDS_TIMEOUT,     /* no (final) response within the timeout           */
    TST_UDS_ERROR        /* protocol error (FC overflow, wrong SN, ...)      */
} Tst_UdsStatusType;

void              Tst_Uds_Init(void);
Std_ReturnType    Tst_Uds_Request(const uint8 *req, uint16 len, boolean functional, uint32 timeoutMs);
void              Tst_Uds_MainFunction(void);                                     /* every 1 ms */
Tst_UdsStatusType Tst_Uds_GetStatus(void);
const uint8      *Tst_Uds_GetResponse(uint16 *len);
uint8             Tst_Uds_GetPendingCount(void);                                  /* 0x78 seen */
void              Tst_Uds_RxIndication(PduIdType rxPduId, const PduInfoType *info);   /* CanIf */

#endif /* TST_UDS_H */
