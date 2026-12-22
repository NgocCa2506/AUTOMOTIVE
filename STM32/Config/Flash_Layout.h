/**
 * @file    Flash_Layout.h
 * @brief   Flash memory map (64 KB, page = 1 KB). Single source of truth,
 *          must match Linker/boot.ld, Linker/app.ld and Tools/ota_pack.py.
 */
#ifndef FLASH_LAYOUT_H
#define FLASH_LAYOUT_H

#define FLASH_BASE_ADDR         0x08000000u
#define FLASH_TOTAL_SIZE        0x00010000u      /* 64 KB */
#define FLASH_PAGE_SIZE         0x00000400u      /* 1 KB  */

#define BOOT_START_ADDR         0x08000000u      /* 16 KB */
#define BOOT_SIZE               0x00004000u
#define BOOT_INFO_ADDR          0x08003FF0u      /* last 16 B of the bootloader (BootIf_BootInfoType) */

#define OTA_FLAG_START_ADDR     0x08004000u      /* 1 KB  */
#define OTA_FLAG_SIZE           0x00000400u

#define APP_HEADER_START_ADDR   0x08004400u      /* 1 KB  */
#define APP_HEADER_SIZE         0x00000400u

#define APP_START_ADDR          0x08004800u      /* 44 KB */
#define APP_MAX_SIZE            0x0000B000u

#define DTC_START_ADDR          0x0800F800u      /* 2 KB = 2 Fee pages */
#define DTC_SIZE                0x00000800u

#define RAM_START_ADDR          0x20000000u
#define RAM_SIZE                0x00005000u      /* 20 KB */

/* OTA download window = App Header + Application (contiguous) */
#define OTA_DL_START_ADDR       APP_HEADER_START_ADDR
#define OTA_DL_MAX_SIZE         (APP_HEADER_SIZE + APP_MAX_SIZE)

#endif /* FLASH_LAYOUT_H */
