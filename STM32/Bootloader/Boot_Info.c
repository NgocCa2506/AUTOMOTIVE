/**
 * @file    Boot_Info.c
 * @brief   [project-specific] Boot Info block, placed by Linker/boot.ld at 0x08003FF0
 *          (last 16 bytes of the bootloader). Read by the App for DID 0xF180.
 */
#include "BootIf.h"
#include "Ecu_Cfg.h"

__attribute__((section(".boot_info"), used))
const BootIf_BootInfoType Boot_Info = {
    BOOTINFO_MAGIC,
    BOOT_SW_VERSION_MAJOR, BOOT_SW_VERSION_MINOR, BOOT_SW_VERSION_PATCH,
    (uint8)ECU_ID,
    { 0xFFFFFFFFu, 0xFFFFFFFFu }
};
