/**
 * @file    NvM.c
 */
#include "NvM.h"
#include "MemIf.h"
#include "Fee.h"

static NvM_RequestResultType nvm_result[NVM_NUM_BLOCKS];

void NvM_Init(void)
{
    uint16 i;
    Fee_Init();
    for (i = 0u; i < NVM_NUM_BLOCKS; i++) { nvm_result[i] = NVM_REQ_OK; }
}

Std_ReturnType NvM_ReadBlock(NvM_BlockIdType blockId, uint8 *dst)
{
    Std_ReturnType ret;
    if ((blockId >= NVM_NUM_BLOCKS) || (dst == NULL_PTR)) { return E_NOT_OK; }
    ret = MemIf_Read(MEMIF_DEVICE_FEE, NvM_BlockCfg[blockId].feeBlockNumber, dst);
    nvm_result[blockId] = (ret == E_OK) ? NVM_REQ_OK : NVM_REQ_INTEGRITY_FAILED;
    return ret;
}

Std_ReturnType NvM_WriteBlock(NvM_BlockIdType blockId, const uint8 *src)
{
    Std_ReturnType ret;
    if ((blockId >= NVM_NUM_BLOCKS) || (src == NULL_PTR)) { return E_NOT_OK; }
    ret = MemIf_Write(MEMIF_DEVICE_FEE, NvM_BlockCfg[blockId].feeBlockNumber, src);
    nvm_result[blockId] = (ret == E_OK) ? NVM_REQ_OK : NVM_REQ_NOT_OK;
    return ret;
}

Std_ReturnType NvM_GetErrorStatus(NvM_BlockIdType blockId, NvM_RequestResultType *res)
{
    if (blockId >= NVM_NUM_BLOCKS) { return E_NOT_OK; }
    *res = nvm_result[blockId];
    return E_OK;
}

Std_ReturnType NvM_EraseAll(void)
{
    return MemIf_Format(MEMIF_DEVICE_FEE);
}
