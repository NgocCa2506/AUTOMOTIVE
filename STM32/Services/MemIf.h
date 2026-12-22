/**
 * @file    MemIf.h
 * @brief   Memory Abstraction Interface (AUTOSAR MemIf, simplified:
 *          one device = Fee, synchronous). Abstracts Fee/Ea from NvM.
 */
#ifndef MEMIF_H
#define MEMIF_H

#include "Std_Types.h"

#define MEMIF_DEVICE_FEE   0u

Std_ReturnType MemIf_Read(uint8 deviceIndex, uint16 blockNumber, uint8 *dst);
Std_ReturnType MemIf_Write(uint8 deviceIndex, uint16 blockNumber, const uint8 *src);
Std_ReturnType MemIf_Format(uint8 deviceIndex);      /* [project-specific] */

#endif /* MEMIF_H */
