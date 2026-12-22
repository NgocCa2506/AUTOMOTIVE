/**
 * @file    Mcu.c
 * @brief   MCU driver - register level.
 *          SYSCLK 72 MHz, AHB 72 MHz, APB1 36 MHz, APB2 72 MHz, Flash 2 WS.
 *          If HSE fails: HSI/2 * 16 = 64 MHz, APB1 32 MHz.
 *          When started by the bootloader the PLL is already running: kept as is.
 *          Note: the reset flags are read (and cleared) by the first image that runs
 *          (= the bootloader); the App then sees MCU_RESET_UNDEFINED.
 */
#include "Mcu.h"
#include "Stm32f103_Reg.h"
#include "Cpu.h"

#define MCU_HSE_TIMEOUT   0x20000u

static uint32        mcu_sysClk  = 8000000u;
static boolean       mcu_hseUsed = FALSE;
static Mcu_ResetType mcu_resetReason = MCU_RESET_UNDEFINED;

static void Mcu_ReadResetReason(void)
{
    uint32 csr = RCC->CSR;
    if ((csr & RCC_CSR_IWDGRSTF) != 0u)      { mcu_resetReason = MCU_WATCHDOG_RESET; }
    else if ((csr & RCC_CSR_SFTRSTF) != 0u)  { mcu_resetReason = MCU_SW_RESET; }
    else if ((csr & RCC_CSR_PORRSTF) != 0u)  { mcu_resetReason = MCU_POWER_ON_RESET; }
    else if ((csr & RCC_CSR_PINRSTF) != 0u)  { mcu_resetReason = MCU_PIN_RESET; }
    else                                     { mcu_resetReason = MCU_RESET_UNDEFINED; }
    RCC->CSR |= RCC_CSR_RMVF;
}

void Mcu_Init(void)
{
    uint32 t;

    Mcu_ReadResetReason();
    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN | RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN;
    DBGMCU_CR |= DBGMCU_CR_IWDG_STOP;          /* freeze IWDG while halted by the debugger */

    /* Already running from PLL (configured by the bootloader before jump) */
    if ((RCC->CFGR & RCC_CFGR_SWS_MSK) == RCC_CFGR_SWS_PLL) {
        mcu_hseUsed = ((RCC->CFGR & RCC_CFGR_PLLSRC) != 0u) ? TRUE : FALSE;
        mcu_sysClk  = (mcu_hseUsed == TRUE) ? 72000000u : 64000000u;
        return;
    }

    /* 1. HSI as system clock, PLL off */
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0u) { }
    RCC->CFGR &= ~RCC_CFGR_SW_MSK;
    RCC->CR   &= ~RCC_CR_PLLON;

    /* 2. Start HSE */
    RCC->CR |= RCC_CR_HSEON;
    for (t = 0u; t < MCU_HSE_TIMEOUT; t++) {
        if ((RCC->CR & RCC_CR_HSERDY) != 0u) { mcu_hseUsed = TRUE; break; }
    }

    /* 3. Flash: prefetch + 2 wait states (48 < SYSCLK <= 72 MHz) */
    FLASH->ACR = (FLASH->ACR & ~FLASH_ACR_LATENCY_MSK) | FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

    /* 4. Prescalers: AHB /1, APB1 /2, APB2 /1 */
    RCC->CFGR &= ~(RCC_CFGR_HPRE_MSK | RCC_CFGR_PPRE1_MSK | RCC_CFGR_PPRE2_MSK);
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;

    /* 5. PLL */
    RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMUL_MSK);
    if (mcu_hseUsed == TRUE) {
        RCC->CFGR |= RCC_CFGR_PLLSRC | RCC_CFGR_PLLMUL(9u);   /* 8 MHz x 9 = 72 MHz      */
        mcu_sysClk = 72000000u;
    } else {
        RCC->CR &= ~RCC_CR_HSEON;
        RCC->CFGR |= RCC_CFGR_PLLMUL(16u);                    /* (8/2) MHz x 16 = 64 MHz */
        mcu_sysClk = 64000000u;
    }
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0u) { }

    /* 6. Switch SYSCLK to PLL */
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW_MSK) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS_MSK) != RCC_CFGR_SWS_PLL) { }
}

uint32  Mcu_GetSysClk(void)   { return mcu_sysClk; }
uint32  Mcu_GetApb1Freq(void) { return mcu_sysClk / 2u; }
uint32  Mcu_GetApb2Freq(void) { return mcu_sysClk; }
boolean Mcu_IsHseUsed(void)   { return mcu_hseUsed; }
Mcu_ResetType Mcu_GetResetReason(void) { return mcu_resetReason; }

void Mcu_PerformReset(void)
{
    Cpu_Dsb();
    SCB->AIRCR = SCB_AIRCR_VECTKEY | (SCB->AIRCR & SCB_AIRCR_PRIGROUP_MSK) | SCB_AIRCR_SYSRESETREQ;
    Cpu_Dsb();
    for (;;) { }
}
