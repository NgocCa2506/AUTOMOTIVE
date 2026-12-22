/**
 * @file    Fls_Cfg.c
 *  BOOT : OTA Flag, App Header, Application
 *  APP  : OTA Flag (programming request), DTC Storage (Fee)
 */
#include "Fls_Cfg.h"
#include "Flash_Layout.h"

#if defined(BUILD_BOOT)
const Fls_WindowType Fls_Windows[] = {
    { OTA_FLAG_START_ADDR,   OTA_FLAG_SIZE },
    { APP_HEADER_START_ADDR, APP_HEADER_SIZE + APP_MAX_SIZE },
};
#else
const Fls_WindowType Fls_Windows[] = {
    { OTA_FLAG_START_ADDR, OTA_FLAG_SIZE },
    { DTC_START_ADDR,      DTC_SIZE },
};
#endif
const uint8 Fls_NumWindows = (uint8)(sizeof(Fls_Windows) / sizeof(Fls_Windows[0]));
