/**
 * @file    NvM.h
 * @brief   NVRAM Manager (AUTOSAR NvM, simplified):
 *          - native blocks only, synchronous Read/Write (no job queue, no RAM mirror)
 *          - block size = FEE_BLOCK_SIZE (24 B), block id -> Fee block number (Config/NvM_Cfg.c)
 *          - NvM_EraseAll: [project-specific] used by 0x14 ClearDiagnosticInformation
 */
#ifndef NVM_H
#define NVM_H

#include "Std_Types.h"
#include "NvM_Cfg.h"

typedef uint16 NvM_BlockIdType;

typedef enum {
    NVM_REQ_OK = 0,
    NVM_REQ_NOT_OK,
    NVM_REQ_INTEGRITY_FAILED,   /* never written / no valid record */
    NVM_REQ_PENDING
} NvM_RequestResultType;

void           NvM_Init(void);
Std_ReturnType NvM_ReadBlock(NvM_BlockIdType blockId, uint8 *dst);
Std_ReturnType NvM_WriteBlock(NvM_BlockIdType blockId, const uint8 *src);
Std_ReturnType NvM_GetErrorStatus(NvM_BlockIdType blockId, NvM_RequestResultType *res);
Std_ReturnType NvM_EraseAll(void);

#endif /* NVM_H */
