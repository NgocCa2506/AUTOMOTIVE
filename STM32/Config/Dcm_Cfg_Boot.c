/**
 * @file    Dcm_Cfg_Boot.c
 * @brief   Dcm configuration of the bootloader image.
 */
#include "Dcm.h"
#include "Boot_Dcm.h"

const Dcm_ServiceCfgType Dcm_ServiceCfg[] = {
    /* SID   sessions        subFn  handler */
    { 0x10u, DCM_SES_ALL,    TRUE,  Dcm_SvcSessionControl       },
    { 0x11u, DCM_SES_ALL,    TRUE,  Dcm_SvcEcuReset             },
    { 0x22u, DCM_SES_ALL,    FALSE, Dcm_SvcReadDid              },
    { 0x31u, DCM_SES_PROG,   TRUE,  Boot_SvcRoutineControl      },
    { 0x34u, DCM_SES_PROG,   FALSE, Boot_SvcRequestDownload     },
    { 0x36u, DCM_SES_PROG,   FALSE, Boot_SvcTransferData        },
    { 0x37u, DCM_SES_PROG,   FALSE, Boot_SvcRequestTransferExit },
    { 0x3Eu, DCM_SES_ALL,    TRUE,  Dcm_SvcTesterPresent        },
};
const uint8 Dcm_NumServices = (uint8)(sizeof(Dcm_ServiceCfg) / sizeof(Dcm_ServiceCfg[0]));

const Dcm_DidCfgType Dcm_DidCfg[] = {
    { 0xF180u, 3u, Boot_ReadDid_F180 },
    { 0xF186u, 1u, Boot_ReadDid_F186 },
    { 0xF189u, 3u, Boot_ReadDid_F189 },
    { 0xF1A0u, 2u, Boot_ReadDid_F1A0 },
};
const uint8 Dcm_NumDids = (uint8)(sizeof(Dcm_DidCfg) / sizeof(Dcm_DidCfg[0]));
