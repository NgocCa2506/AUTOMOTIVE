/**
 * @file    Gpt.c
 * @brief   SysTick 1 ms tick.
 */
#include "Gpt.h"
#include "Mcu.h"
#include "Stm32f103_Reg.h"

static volatile uint32 gpt_tickMs = 0u;

void SysTick_Handler(void)
{
    gpt_tickMs++;
}

void Gpt_Init(void)
{
    SYSTICK->CTRL = 0u;
    SYSTICK->LOAD = (Mcu_GetSysClk() / 1000u) - 1u;
    SYSTICK->VAL  = 0u;
    SCB->SHP[11]  = 0xF0u;   /* SysTick lowest priority */
    SYSTICK->CTRL = SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_TICKINT | SYSTICK_CTRL_ENABLE;
}

void Gpt_DeInit(void)
{
    SYSTICK->CTRL = 0u;
    SCB->ICSR = SCB_ICSR_PENDSTCLR;
}

uint32 Gpt_GetTickMs(void)
{
    return gpt_tickMs;
}

void Gpt_DelayMs(uint32 ms)
{
    uint32 start = gpt_tickMs;
    while ((uint32)(gpt_tickMs - start) < ms) { }
}
