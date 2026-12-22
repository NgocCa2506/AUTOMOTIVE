/**
 * @file    NvM_Cfg.c
 */
#include "NvM.h"

const NvM_BlockCfgType NvM_BlockCfg[NVM_NUM_BLOCKS] = {
    { 0x0010u },   /* Dem event 0 */
    { 0x0011u },   /* Dem event 1 */
    { 0x0012u },   /* Dem event 2 */
    { 0x0013u },   /* Dem event 3 */
    { 0x0014u },   /* Dem event 4 (MCU1/3 low pressure #1) */
    { 0x0015u },   /* Dem event 5 (MCU1/3 low pressure #2) */
};
