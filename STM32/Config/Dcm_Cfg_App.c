/**
 * @file    Dcm_Cfg_App.c
 * @brief   Dcm configuration of the application image.
 */
#include "Dcm.h"
#include "Dcm_Dtc.h"
#include "Dcm_Mem.h"
#include "App_Dcm.h"
#include "Rte.h"

const Dcm_ServiceCfgType Dcm_ServiceCfg[] = {
    /* SID   sessions         subFn  handler */
    { 0x10u, DCM_SES_ALL,     TRUE,  Dcm_SvcSessionControl },
    { 0x11u, DCM_SES_ALL,     TRUE,  Dcm_SvcEcuReset       },
    { 0x14u, DCM_SES_DEF_EXT, FALSE, Dcm_SvcClearDtc       },
    { 0x19u, DCM_SES_DEF_EXT, TRUE,  Dcm_SvcReadDtcInfo    },
    { 0x22u, DCM_SES_ALL,     FALSE, Dcm_SvcReadDid        },
    { 0x23u, DCM_SES_MASK(DCM_EXTENDED_SESSION), FALSE, Dcm_SvcReadMemByAddr },   /* phase 9: firmware backup */
    { 0x3Eu, DCM_SES_ALL,     TRUE,  Dcm_SvcTesterPresent  },
};
const uint8 Dcm_NumServices = (uint8)(sizeof(Dcm_ServiceCfg) / sizeof(Dcm_ServiceCfg[0]));

const Dcm_DidCfgType Dcm_DidCfg[] = {
    { 0xF180u, 3u, App_ReadDid_F180 },   /* Bootloader SW version (Boot Info) */
    { 0xF186u, 1u, App_ReadDid_F186 },   /* Active diagnostic session         */
    { 0xF189u, 3u, App_ReadDid_F189 },   /* Application SW version (Header)   */
    { 0xF1A0u, 2u, App_ReadDid_F1A0 },   /* ECU ID, mode (0 App / 1 Boot)     */
#if (ECU_NUM_BMP280 > 0u)
    { 0x0101u, 7u, Rte_DcmRead_0101 },   /* BMP280 #1: T s16 0.01C, P u32 Pa, valid */
    { 0x0102u, 7u, Rte_DcmRead_0102 },   /* BMP280 #2                               */
#endif
#if (ECU_HAS_IR == 1u)
    { 0x0103u, 1u, Rte_DcmRead_0103 },   /* IR: 1 obstacle / 0 none                 */
#endif
#if (ECU_HAS_INA219 == 1u)
    { 0x0201u, 7u, Rte_DcmRead_0201 },   /* INA219: mV u16, mA s16, mW u16, valid   */
#endif
};
const uint8 Dcm_NumDids = (uint8)(sizeof(Dcm_DidCfg) / sizeof(Dcm_DidCfg[0]));
