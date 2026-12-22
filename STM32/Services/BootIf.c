/**
 * @file    BootIf.c
 * @brief   [project-specific] Boot <-> App shared functions.
 */
#include "BootIf.h"
#include "Flash_Layout.h"
#include "Fls.h"
#include "Crc.h"
#include "Lib.h"

typedef char BootIf_HdrSizeCheck[(sizeof(BootIf_AppHeaderType) == 32u) ? 1 : -1];
typedef char BootIf_FlagSizeCheck[(sizeof(BootIf_OtaFlagType) == 16u) ? 1 : -1];
typedef char BootIf_InfoSizeCheck[(sizeof(BootIf_BootInfoType) == 16u) ? 1 : -1];

BootIf_AppStatusType BootIf_ValidateHeader(const BootIf_AppHeaderType *hdr, uint8 ecuId)
{
    if ((hdr->magic != APPHDR_MAGIC) || (hdr->headerVersion != APPHDR_VERSION) ||
        (Crc_CalculateCRC32((const uint8 *)hdr, APPHDR_CRC_LEN, 0u, TRUE) != hdr->headerCrc32)) {
        return BOOTIF_APP_NO_HEADER;
    }
    if (hdr->ecuId != ecuId) { return BOOTIF_APP_WRONG_ECU; }
    if ((hdr->appStart != APP_START_ADDR) || (hdr->appSize < 8u) || (hdr->appSize > APP_MAX_SIZE)) {
        return BOOTIF_APP_BAD_LAYOUT;
    }
    return BOOTIF_APP_OK;
}

BootIf_AppStatusType BootIf_CheckImage(const BootIf_AppHeaderType *hdr)
{
    uint8  chunk[64];
    uint32 off, crc = 0u;
    uint32 vec[2];

    for (off = 0u; off < hdr->appSize; off += sizeof(chunk)) {
        uint32 n = hdr->appSize - off;
        if (n > sizeof(chunk)) { n = sizeof(chunk); }
        (void)Fls_Read(APP_START_ADDR + off, chunk, n);
        crc = Crc_CalculateCRC32(chunk, n, crc, (off == 0u) ? TRUE : FALSE);
    }
    if (crc != hdr->appCrc32) { return BOOTIF_APP_BAD_CRC; }

    (void)Fls_Read(APP_START_ADDR, (uint8 *)vec, sizeof(vec));
    if ((vec[0] < RAM_START_ADDR) || (vec[0] > (RAM_START_ADDR + RAM_SIZE)) ||
        ((vec[1] & 1u) == 0u) ||                                       /* Thumb bit */
        (vec[1] < APP_START_ADDR) || (vec[1] >= (APP_START_ADDR + hdr->appSize))) {
        return BOOTIF_APP_BAD_VECTOR;
    }
    return BOOTIF_APP_OK;
}

Std_ReturnType BootIf_ReadHeader(BootIf_AppHeaderType *hdr)
{
    if (Fls_Read(APP_HEADER_START_ADDR, (uint8 *)hdr, sizeof(*hdr)) != E_OK) { return E_NOT_OK; }
    if ((hdr->magic != APPHDR_MAGIC) || (hdr->headerVersion != APPHDR_VERSION) ||
        (Crc_CalculateCRC32((const uint8 *)hdr, APPHDR_CRC_LEN, 0u, TRUE) != hdr->headerCrc32)) {
        return E_NOT_OK;
    }
    return E_OK;
}

BootIf_AppStatusType BootIf_CheckApp(uint8 ecuId)
{
    BootIf_AppHeaderType hdr;
    BootIf_AppStatusType st;
    (void)Fls_Read(APP_HEADER_START_ADDR, (uint8 *)&hdr, sizeof(hdr));
    st = BootIf_ValidateHeader(&hdr, ecuId);
    if (st == BOOTIF_APP_OK) { st = BootIf_CheckImage(&hdr); }
    return st;
}

boolean BootIf_IsProgRequested(uint8 ecuId)
{
    BootIf_OtaFlagType f;
    (void)Fls_Read(OTA_FLAG_START_ADDR, (uint8 *)&f, sizeof(f));
    return ((f.magic == OTAFLAG_MAGIC) && (f.request == OTAFLAG_REQ_PROG) && (f.ecuId == ecuId) &&
            (Crc_CalculateCRC32((const uint8 *)&f, OTAFLAG_CRC_LEN, 0u, TRUE) == f.crc32)) ? TRUE : FALSE;
}

Std_ReturnType BootIf_SetProgRequest(uint8 ecuId)
{
    BootIf_OtaFlagType f;
    f.magic       = OTAFLAG_MAGIC;
    f.request     = OTAFLAG_REQ_PROG;
    f.ecuId       = ecuId;
    f.reserved[0] = 0xFFu; f.reserved[1] = 0xFFu; f.reserved[2] = 0xFFu;
    f.crc32       = Crc_CalculateCRC32((const uint8 *)&f, OTAFLAG_CRC_LEN, 0u, TRUE);
    if (Fls_IsBlank(OTA_FLAG_START_ADDR, OTA_FLAG_SIZE) == FALSE) {
        if (Fls_Erase(OTA_FLAG_START_ADDR, OTA_FLAG_SIZE) != E_OK) { return E_NOT_OK; }
    }
    if (Fls_Write(OTA_FLAG_START_ADDR, (const uint8 *)&f, sizeof(f)) != E_OK) { return E_NOT_OK; }
    return (BootIf_IsProgRequested(ecuId) == TRUE) ? E_OK : E_NOT_OK;
}

Std_ReturnType BootIf_ClearProgRequest(void)
{
    if (Fls_IsBlank(OTA_FLAG_START_ADDR, OTA_FLAG_SIZE) == TRUE) { return E_OK; }
    return Fls_Erase(OTA_FLAG_START_ADDR, OTA_FLAG_SIZE);
}

Std_ReturnType BootIf_ReadBootVersion(uint8 *ver3)
{
    BootIf_BootInfoType bi;
    (void)Fls_Read(BOOT_INFO_ADDR, (uint8 *)&bi, sizeof(bi));
    if (bi.magic == BOOTINFO_MAGIC) {
        ver3[0] = bi.verMajor; ver3[1] = bi.verMinor; ver3[2] = bi.verPatch;
        return E_OK;
    }
    ver3[0] = 0xFFu; ver3[1] = 0xFFu; ver3[2] = 0xFFu;
    return E_NOT_OK;
}

Std_ReturnType BootIf_ReadAppVersion(uint8 *ver3)
{
    BootIf_AppHeaderType hdr;
    if (BootIf_ReadHeader(&hdr) == E_OK) {
        ver3[0] = (uint8)(hdr.swVersion >> 16);
        ver3[1] = (uint8)(hdr.swVersion >> 8);
        ver3[2] = (uint8)hdr.swVersion;
        return E_OK;
    }
    ver3[0] = 0xFFu; ver3[1] = 0xFFu; ver3[2] = 0xFFu;
    return E_NOT_OK;
}
