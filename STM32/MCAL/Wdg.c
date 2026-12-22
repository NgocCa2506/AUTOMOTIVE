/**
 * @file    Wdg.c
 * @brief   IWDG: LSI ~40 kHz / 64 = 625 Hz, reload 1250 -> ~2 s
 *          (LSI tolerance 30..60 kHz -> 1.3 s .. 2.7 s).
 *          Disabled with WDG=0 (Makefile) for debugging.
 */
#include "Wdg.h"
#include "Stm32f103_Reg.h"

#ifndef WDG_ENABLE
#define WDG_ENABLE 1
#endif

void Wdg_Init(void)
{
#if (WDG_ENABLE == 1)
    IWDG->KR  = 0x5555u;     /* unlock PR/RLR */
    IWDG->PR  = 4u;          /* /64           */
    IWDG->RLR = 1250u;
    IWDG->KR  = 0xAAAAu;     /* reload        */
    IWDG->KR  = 0xCCCCu;     /* start         */
#endif
}

void Wdg_Trigger(void)
{
    IWDG->KR = 0xAAAAu;      /* harmless when IWDG was never started */
}
