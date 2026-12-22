#ifndef SIM_COMMON_H
#define SIM_COMMON_H
#include <stdio.h>
#include <string.h>
#include "mock_mcal.h"
#include "BootIf.h"
#include "Flash_Layout.h"
#include "Ecu_Cfg.h"

extern int t_pass, t_fail;
#define CHECK(cond, msg) do { if (cond) { t_pass++; printf("  [PASS] %s\n", msg); } \
                              else { t_fail++; printf("  [FAIL] %s  (%s:%d)\n", msg, __FILE__, __LINE__); } } while (0)

static inline void sim_write_bootinfo(void)
{
    BootIf_BootInfoType bi;
    memset(&bi, 0xFF, sizeof bi);
    bi.magic = BOOTINFO_MAGIC; bi.verMajor = BOOT_SW_VERSION_MAJOR; bi.verMinor = BOOT_SW_VERSION_MINOR;
    bi.verPatch = BOOT_SW_VERSION_PATCH; bi.ecuId = (uint8)ECU_ID;
    memcpy(&sim_flash[BOOT_INFO_ADDR - SIM_FLASH_BASE], &bi, sizeof bi);
}
static inline int sim_flag_set(void) { return BootIf_IsProgRequested((uint8)ECU_ID) == TRUE; }
#endif
