#include "StbM.h"
#include "Gw_Cfg.h"
#include "Gpt.h"
#include <time.h>
#include <Arduino.h>

#define STBM_MIN_VALID_TIME  1700000000UL     /* before 2023-11: not a real clock */

static boolean stbm_iviValid = FALSE;
static uint32  stbm_iviUnix;
static uint32  stbm_iviTick;

void StbM_Init(void)
{
    configTime(0, 0, GW_NTP_SERVER_1, GW_NTP_SERVER_2);
}

void StbM_SetIviTime(uint32 unixSeconds)
{
    if ((unsigned long)unixSeconds <= STBM_MIN_VALID_TIME) { return; }
    stbm_iviUnix  = unixSeconds;
    stbm_iviTick  = Gpt_GetTickMs();
    stbm_iviValid = TRUE;
}

StbM_SourceType StbM_GetSource(void)
{
    if ((unsigned long)time(nullptr) > STBM_MIN_VALID_TIME) { return STBM_SRC_NTP; }
    return (stbm_iviValid == TRUE) ? STBM_SRC_IVI : STBM_SRC_NONE;
}

Std_ReturnType StbM_GetCurrentTime(uint32 *unixSeconds, boolean *synchronised)
{
    time_t t = time(nullptr);
    if ((unsigned long)t > STBM_MIN_VALID_TIME) {
        *unixSeconds = (uint32)t;
        *synchronised = TRUE;
    } else if (stbm_iviValid == TRUE) {
        *unixSeconds = stbm_iviUnix + (uint32)(Gpt_GetTickMs() - stbm_iviTick) / 1000u;
        *synchronised = TRUE;
    } else {
        *unixSeconds = (uint32)t;
        *synchronised = FALSE;
    }
    return E_OK;
}
