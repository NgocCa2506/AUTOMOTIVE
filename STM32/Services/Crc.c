/**
 * @file    Crc.c
 * @brief   Nibble-table implementation (16 entries = 64 B): small enough for the
 *          bootloader, 44 KB in ~10-15 ms at 72 MHz.
 *          NOTE: the STM32F1 hardware CRC unit is NOT used: it is non-reflected and
 *          would not match zlib.crc32().
 */
#include "Crc.h"

static const uint32 Crc_Nibble[16] = {
    0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu, 0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
    0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu, 0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu
};

uint32 Crc_CalculateCRC32(const uint8 *data, uint32 len, uint32 startValue, boolean isFirstCall)
{
    uint32 crc = (isFirstCall == TRUE) ? 0xFFFFFFFFu : (startValue ^ 0xFFFFFFFFu);
    uint32 i;
    for (i = 0u; i < len; i++) {
        crc ^= data[i];
        crc = (crc >> 4) ^ Crc_Nibble[crc & 0xFu];
        crc = (crc >> 4) ^ Crc_Nibble[crc & 0xFu];
    }
    return crc ^ 0xFFFFFFFFu;
}
