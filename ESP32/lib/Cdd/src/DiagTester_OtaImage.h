/**
 * @file    DiagTester_OtaImage.h
 * @brief   OTA file = [App Header 1 KB][App code] from Tools/ota_pack.py (Auto_STM32).
 *          Header (LE): 0x00 'APPH' 0x48505041 | 0x04 u16 ver 1 | 0x06 ecuId | 0x07 FF | 0x08 swVersion 0x00MMmmpp
 *                       0x0C appStart 0x08004800 | 0x10 appSize | 0x14 appCrc32 | 0x18 buildTime | 0x1C headerCrc32
 */
#ifndef DIAGTESTER_OTAIMAGE_H
#define DIAGTESTER_OTAIMAGE_H

#include "DiagTester_Types.h"

namespace DiagTester {

static const uint32_t OTA_HEADER_SIZE  = 1024u;
static const uint32_t OTA_APP_START    = 0x08004800u;
static const uint32_t OTA_APP_MAX_SIZE = 45056u;
static const uint32_t OTA_DL_ADDR      = 0x08004400u;
static const uint32_t OTA_HDR_MAGIC    = 0x48505041u;

struct OtaHeader {
    uint8_t  ecuId;
    uint8_t  verMajor, verMinor, verPatch;
    uint32_t appSize;
    uint32_t appCrc32;
    uint32_t buildTime;
};

class IOtaSource {
public:
    virtual ~IOtaSource() {}
    virtual uint32_t size() = 0;
    virtual bool     read(uint32_t offset, uint8_t* buf, uint32_t len) = 0;
};

enum OtaImageError {
    OTA_IMG_OK = 0, OTA_IMG_READ, OTA_IMG_SIZE, OTA_IMG_MAGIC, OTA_IMG_HDR_CRC,
    OTA_IMG_LAYOUT, OTA_IMG_APP_CRC, OTA_IMG_VECTOR
};

OtaImageError otaImageCheck(IOtaSource& src, OtaHeader& hdr, void (*yieldFn)() = 0);
const char*   otaImageErrorText(OtaImageError e);

} // namespace DiagTester

#endif
