/**
 * @file    MemIf.c
 */
#include "MemIf.h"
#include "Fee.h"

Std_ReturnType MemIf_Read(uint8 deviceIndex, uint16 blockNumber, uint8 *dst)
{
    return (deviceIndex == MEMIF_DEVICE_FEE) ? Fee_Read(blockNumber, dst) : E_NOT_OK;
}

Std_ReturnType MemIf_Write(uint8 deviceIndex, uint16 blockNumber, const uint8 *src)
{
    return (deviceIndex == MEMIF_DEVICE_FEE) ? Fee_Write(blockNumber, src) : E_NOT_OK;
}

Std_ReturnType MemIf_Format(uint8 deviceIndex)
{
    return (deviceIndex == MEMIF_DEVICE_FEE) ? Fee_Format() : E_NOT_OK;
}
