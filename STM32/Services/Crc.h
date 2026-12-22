/**
 * @file    Crc.h
 * @brief   CRC library (AUTOSAR Crc): CRC-32 IEEE 802.3
 *          poly 0x04C11DB7 reflected (0xEDB88320), init/xorout 0xFFFFFFFF.
 *          Identical to Python zlib.crc32(). Check value "123456789" = 0xCBF43926.
 */
#ifndef CRC_H
#define CRC_H

#include "Std_Types.h"

uint32 Crc_CalculateCRC32(const uint8 *data, uint32 len, uint32 startValue, boolean isFirstCall);

#endif /* CRC_H */
