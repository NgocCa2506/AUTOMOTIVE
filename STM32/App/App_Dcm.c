/**
 * @file    App_Dcm.c
 * @brief   Dcm callouts + DIDs of the application.
 *          10 02 (only from Extended session): write OTA Flag, answer 50 02, reset
 *          -> the bootloader starts in Programming session.
 */
#include "App_Dcm.h"
#include "BootIf.h"
#include "Ecu_Cfg.h"
#include "Mcu.h"

Std_ReturnType DcmCallout_SessionChange(uint8 oldSes, uint8 newSes, Dcm_NegativeResponseCodeType *nrc)
{
    if (newSes == DCM_PROGRAMMING_SESSION) {
        if (oldSes != DCM_EXTENDED_SESSION) {
            *nrc = DCM_E_SUBFUNCTIONNOTSUPPORTEDINACTIVESESSION;   /* 10 03 required first */
            return E_NOT_OK;
        }
        if (BootIf_SetProgRequest((uint8)ECU_ID) != E_OK) {
            *nrc = DCM_E_CONDITIONSNOTCORRECT;
            return E_NOT_OK;
        }
        Dcm_RequestResetAfterResponse();                           /* -> Bootloader */
    }
    return E_OK;
}

void DcmCallout_S3Timeout(uint8 oldSes)
{
    (void)oldSes;          /* App: just back to default session */
}

void DcmCallout_PerformReset(void)
{
    Mcu_PerformReset();
}

Std_ReturnType App_ReadDid_F180(uint8 *out)
{
    (void)BootIf_ReadBootVersion(out);                  /* Boot Info @0x08003FF0 */
    return E_OK;
}

Std_ReturnType App_ReadDid_F186(uint8 *out)
{
    out[0] = Dcm_GetActiveSession();
    return E_OK;
}

Std_ReturnType App_ReadDid_F189(uint8 *out)
{
    (void)BootIf_ReadAppVersion(out);                   /* App Header */
    return E_OK;
}

Std_ReturnType App_ReadDid_F1A0(uint8 *out)
{
    out[0] = (uint8)ECU_ID;
    out[1] = 0u;                                        /* running the Application */
    return E_OK;
}
