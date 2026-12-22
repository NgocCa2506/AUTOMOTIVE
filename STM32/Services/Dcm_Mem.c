/**
 * @file    Dcm_Mem.c
 */
#include "Dcm_Mem.h"
#include "Flash_Layout.h"
#include "Fls.h"
#include "Lib.h"

Std_ReturnType Dcm_SvcReadMemByAddr(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    uint32 addr, len;
    const uint32 lo = APP_HEADER_START_ADDR;
    const uint32 hi = APP_START_ADDR + APP_MAX_SIZE;          /* exclusive */
    (void)op;

    if ((msg->reqDataLen != 7u) || (msg->reqData[0] != DCM_MEM_ALFID)) {
        *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT;
        return E_NOT_OK;
    }
    addr = Lib_GetU32BE(&msg->reqData[1]);
    len  = Lib_GetU16BE(&msg->reqData[5]);
    if ((len == 0u) || (len > DCM_MEM_MAX_READ) || (addr < lo) || (addr >= hi) || (len > (hi - addr))) {
        *nrc = DCM_E_REQUESTOUTOFRANGE;
        return E_NOT_OK;
    }
    if (Fls_Read(addr, msg->resData, len) != E_OK) {
        *nrc = DCM_E_GENERALREJECT;
        return E_NOT_OK;
    }
    msg->resDataLen = (uint16)len;
    return E_OK;
}
