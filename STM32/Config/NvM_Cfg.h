/**
 * @file    NvM_Cfg.h
 * @brief   NvM blocks: one block per Dem event (block id = event index).
 */
#ifndef NVM_CFG_H
#define NVM_CFG_H

#include "Std_Types.h"

#define NVM_NUM_BLOCKS          6u      /* MCU1/3: 6 Dem events (phase 8), MCU2: 4 used */
#define NVM_BLOCK_DEM_EVENT(n)  ((uint16)(n))

typedef struct {
    uint16 feeBlockNumber;
} NvM_BlockCfgType;

extern const NvM_BlockCfgType NvM_BlockCfg[NVM_NUM_BLOCKS];

#endif /* NVM_CFG_H */
