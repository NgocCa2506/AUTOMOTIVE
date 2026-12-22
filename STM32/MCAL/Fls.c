/**
 * @file    Fls.c
 * @brief   STM32F1 FPEC driver - register level.
 *          Erase: PER + AR + STRT.  Program: PG + half-word write + read-back.
 *          The CPU stalls while flash is busy (code runs from flash): ~20-40 ms per page.
 */
#include "Fls.h"
#include "Fls_Cfg.h"
#include "Flash_Layout.h"
#include "Stm32f103_Reg.h"
#include "Lib.h"

boolean Fls_IsAllowed(uint32 addr, uint32 len)
{
    uint32 i;
    if ((len == 0u) || (addr < (BOOT_START_ADDR + BOOT_SIZE))) { return FALSE; }
    for (i = 0u; i < Fls_NumWindows; i++) {
        uint32 ws = Fls_Windows[i].start;
        uint32 we = ws + Fls_Windows[i].size;
        if ((addr >= ws) && (addr < we) && (len <= (we - addr))) { return TRUE; }
    }
    return FALSE;
}

static void Fls_Unlock(void)
{
    if ((FLASH->CR & FLASH_CR_LOCK) != 0u) {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }
}

static void Fls_Lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;
}

static Std_ReturnType Fls_WaitReady(void)
{
    uint32 sr;
    while ((FLASH->SR & FLASH_SR_BSY) != 0u) { }
    sr = FLASH->SR;
    FLASH->SR = FLASH_SR_EOP | FLASH_SR_PGERR | FLASH_SR_WRPRTERR;   /* write 1 to clear */
    return ((sr & (FLASH_SR_PGERR | FLASH_SR_WRPRTERR)) == 0u) ? E_OK : E_NOT_OK;
}

void Fls_Init(void)
{
    (void)Fls_WaitReady();
    Fls_Lock();
}

Std_ReturnType Fls_Erase(uint32 addr, uint32 len)
{
    Std_ReturnType ret = E_OK;
    uint32 a;

    if (((addr % FLASH_PAGE_SIZE) != 0u) || ((len % FLASH_PAGE_SIZE) != 0u) ||
        (Fls_IsAllowed(addr, len) == FALSE)) {
        return E_NOT_OK;
    }

    Fls_Unlock();
    for (a = addr; (a < (addr + len)) && (ret == E_OK); a += FLASH_PAGE_SIZE) {
        (void)Fls_WaitReady();
        FLASH->CR |= FLASH_CR_PER;
        FLASH->AR  = a;
        FLASH->CR |= FLASH_CR_STRT;
        ret = Fls_WaitReady();
        FLASH->CR &= ~FLASH_CR_PER;
        if ((ret == E_OK) && (Fls_IsBlank(a, FLASH_PAGE_SIZE) == FALSE)) { ret = E_NOT_OK; }
    }
    Fls_Lock();
    return ret;
}

Std_ReturnType Fls_Write(uint32 addr, const uint8 *src, uint32 len)
{
    Std_ReturnType ret = E_OK;
    uint32 i;

    if (((addr & 1u) != 0u) || (Fls_IsAllowed(addr, len + (len & 1u)) == FALSE)) {
        return E_NOT_OK;
    }

    Fls_Unlock();
    for (i = 0u; (i < len) && (ret == E_OK); i += 2u) {
        volatile uint16 *dst = (volatile uint16 *)(addr + i);
        uint16 hi = ((i + 1u) < len) ? (uint16)src[i + 1u] : 0xFFu;   /* odd length: pad 0xFF */
        uint16 hw = (uint16)((uint16)src[i] | (uint16)(hi << 8));

        if (*dst == hw) { continue; }                       /* already programmed */
        if (*dst != 0xFFFFu) { ret = E_NOT_OK; break; }     /* not erased         */

        (void)Fls_WaitReady();
        FLASH->CR |= FLASH_CR_PG;
        *dst = hw;
        ret = Fls_WaitReady();
        FLASH->CR &= ~FLASH_CR_PG;
        if ((ret == E_OK) && (*dst != hw)) { ret = E_NOT_OK; }   /* read-back verify */
    }
    Fls_Lock();
    return ret;
}

Std_ReturnType Fls_Read(uint32 addr, uint8 *dst, uint32 len)
{
    if ((addr < FLASH_BASE_ADDR) || ((addr + len) > (FLASH_BASE_ADDR + FLASH_TOTAL_SIZE))) {
        return E_NOT_OK;
    }
    Lib_MemCopy(dst, (const void *)addr, len);
    return E_OK;
}

boolean Fls_IsBlank(uint32 addr, uint32 len)
{
    const volatile uint32 *p = (const volatile uint32 *)addr;
    uint32 i;
    for (i = 0u; i < (len / 4u); i++) {
        if (p[i] != 0xFFFFFFFFu) { return FALSE; }
    }
    return TRUE;
}
