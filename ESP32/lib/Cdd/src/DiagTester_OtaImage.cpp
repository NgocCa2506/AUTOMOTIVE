#include "DiagTester_OtaImage.h"
#include "DiagTester_Crc32.h"

namespace DiagTester {

OtaImageError otaImageCheck(IOtaSource& src, OtaHeader& hdr, void (*yieldFn)())
{
    uint8_t h[32];
    uint32_t total = src.size();
    if (total <= OTA_HEADER_SIZE + 8u || total > OTA_HEADER_SIZE + OTA_APP_MAX_SIZE) return OTA_IMG_SIZE;
    if (!src.read(0, h, sizeof(h))) return OTA_IMG_READ;
    if (getU32LE(&h[0]) != OTA_HDR_MAGIC || getU16LE(&h[4]) != 1u) return OTA_IMG_MAGIC;
    if (crc32Update(0, h, 28) != getU32LE(&h[28])) return OTA_IMG_HDR_CRC;

    uint32_t ver = getU32LE(&h[8]);
    hdr.ecuId     = h[6];
    hdr.verMajor  = uint8_t(ver >> 16);
    hdr.verMinor  = uint8_t(ver >> 8);
    hdr.verPatch  = uint8_t(ver);
    hdr.appSize   = getU32LE(&h[16]);
    hdr.appCrc32  = getU32LE(&h[20]);
    hdr.buildTime = getU32LE(&h[24]);
    if (hdr.ecuId < 1 || hdr.ecuId > NUM_ECUS || getU32LE(&h[12]) != OTA_APP_START ||
        hdr.appSize < 8u || hdr.appSize > OTA_APP_MAX_SIZE) return OTA_IMG_LAYOUT;
    if (total != OTA_HEADER_SIZE + hdr.appSize) return OTA_IMG_SIZE;

    uint8_t buf[256];
    uint32_t crc = 0, off = 0, sp = 0, rst = 0;
    while (off < hdr.appSize) {
        uint32_t n = hdr.appSize - off;
        if (n > sizeof(buf)) n = sizeof(buf);
        if (!src.read(OTA_HEADER_SIZE + off, buf, n)) return OTA_IMG_READ;
        if (off == 0) { sp = getU32LE(&buf[0]); rst = getU32LE(&buf[4]); }
        crc = crc32Update(crc, buf, n);
        off += n;
        if (yieldFn) yieldFn();
    }
    if (crc != hdr.appCrc32) return OTA_IMG_APP_CRC;
    if (sp < 0x20000000u || sp > 0x20005000u || (rst & 1u) == 0u ||
        (rst & ~1u) < OTA_APP_START || (rst & ~1u) >= OTA_APP_START + hdr.appSize) return OTA_IMG_VECTOR;
    return OTA_IMG_OK;
}

const char* otaImageErrorText(OtaImageError e)
{
    switch (e) {
    case OTA_IMG_OK:      return "OK";
    case OTA_IMG_READ:    return "Cannot read the OTA file";
    case OTA_IMG_SIZE:    return "File size invalid (must be 1 KB header + app <= 44 KB)";
    case OTA_IMG_MAGIC:   return "Not an OTA file (use ota_mcuN_vX.Y.Z.bin from 'make')";
    case OTA_IMG_HDR_CRC: return "App Header CRC wrong";
    case OTA_IMG_LAYOUT:  return "App Header layout / ECU ID invalid";
    case OTA_IMG_APP_CRC: return "Application CRC32 wrong";
    case OTA_IMG_VECTOR:  return "Application vector table invalid";
    default:              return "Unknown";
    }
}

} // namespace DiagTester
