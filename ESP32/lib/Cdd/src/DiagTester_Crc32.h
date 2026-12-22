/**
 * @file    DiagTester_Crc32.h
 * @brief   CRC-32 IEEE (= zlib.crc32 = Crc_CalculateCRC32 of the STM32). Start with crc = 0.
 */
#ifndef DIAGTESTER_CRC32_H
#define DIAGTESTER_CRC32_H

#include "DiagTester_Types.h"

namespace DiagTester {
uint32_t crc32Update(uint32_t crc, const uint8_t* data, size_t len);
}

#endif
