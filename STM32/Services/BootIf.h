/**
 * @file    BootIf.h
 * @brief   [project-specific] Shared Boot <-> App interface:
 *          Boot Info (0x08003FF0), OTA Flag (0x08004000), App Header (0x08004400).
 *          Layouts: 20_OTA_FLAG_1KB.md, 30_APP_HEADER_1KB.md, Tools/ota_pack.py.
 */
#ifndef BOOTIF_H
#define BOOTIF_H

#include "Std_Types.h"

/* ---------------------------------------------------------- App Header */
#define APPHDR_MAGIC        0x48505041u   /* "APPH" */
#define APPHDR_VERSION      0x0001u
#define APPHDR_CRC_LEN      28u           /* header CRC covers bytes 0x00..0x1B */

typedef struct {
    uint32 magic;          /* 0x00 APPHDR_MAGIC                           */
    uint16 headerVersion;  /* 0x04 APPHDR_VERSION                         */
    uint8  ecuId;          /* 0x06 1..3 - image only accepted by this ECU */
    uint8  reserved;       /* 0x07 0xFF                                   */
    uint32 swVersion;      /* 0x08 0x00MMmmpp (major, minor, patch)       */
    uint32 appStart;       /* 0x0C APP_START_ADDR                         */
    uint32 appSize;        /* 0x10 bytes of App.bin                       */
    uint32 appCrc32;       /* 0x14 CRC-32 of App.bin                      */
    uint32 buildTime;      /* 0x18 unix time of packing                   */
    uint32 headerCrc32;    /* 0x1C CRC-32 of bytes 0x00..0x1B             */
} BootIf_AppHeaderType;    /* 32 bytes, rest of the 1 KB page = 0xFF     */

/* ------------------------------------------------------------ OTA Flag */
#define OTAFLAG_MAGIC       0x4741464Fu   /* "OFAG" */
#define OTAFLAG_REQ_PROG    0x50524F47u   /* "GORP" = OTA_REQUEST */
#define OTAFLAG_CRC_LEN     12u

typedef struct {
    uint32 magic;          /* 0x00 */
    uint32 request;        /* 0x04 */
    uint8  ecuId;          /* 0x08 */
    uint8  reserved[3];    /* 0x09 0xFF */
    uint32 crc32;          /* 0x0C CRC-32 of bytes 0x00..0x0B */
} BootIf_OtaFlagType;      /* 16 bytes */

/* ----------------------------------------------------------- Boot Info */
#define BOOTINFO_MAGIC      0x544F4F42u   /* "BOOT" */

typedef struct {
    uint32 magic;
    uint8  verMajor;
    uint8  verMinor;
    uint8  verPatch;
    uint8  ecuId;
    uint32 reserved[2];
} BootIf_BootInfoType;     /* 16 bytes @ BOOT_INFO_ADDR */

typedef enum {
    BOOTIF_APP_OK = 0,
    BOOTIF_APP_NO_HEADER,      /* magic / header version / header CRC wrong */
    BOOTIF_APP_WRONG_ECU,
    BOOTIF_APP_BAD_LAYOUT,     /* start / size out of range                 */
    BOOTIF_APP_BAD_CRC,
    BOOTIF_APP_BAD_VECTOR      /* initial SP / reset handler not plausible  */
} BootIf_AppStatusType;

BootIf_AppStatusType BootIf_ValidateHeader(const BootIf_AppHeaderType *hdr, uint8 ecuId);
BootIf_AppStatusType BootIf_CheckImage(const BootIf_AppHeaderType *hdr);    /* CRC + vectors in flash */
BootIf_AppStatusType BootIf_CheckApp(uint8 ecuId);                          /* header in flash + image */
Std_ReturnType       BootIf_ReadHeader(BootIf_AppHeaderType *hdr);          /* E_OK if header valid    */

boolean              BootIf_IsProgRequested(uint8 ecuId);
Std_ReturnType       BootIf_SetProgRequest(uint8 ecuId);     /* App, before reset to boot           */
Std_ReturnType       BootIf_ClearProgRequest(void);          /* Boot, after App Header is written   */

Std_ReturnType       BootIf_ReadBootVersion(uint8 *ver3);    /* FF FF FF if no boot info            */
Std_ReturnType       BootIf_ReadAppVersion(uint8 *ver3);     /* FF FF FF if no valid header         */

#endif /* BOOTIF_H */
