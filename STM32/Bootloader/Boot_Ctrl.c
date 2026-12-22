/**
 * @file    Boot_Ctrl.c
 * @brief   Decision table (10_BOOTLOADER_16KB.md):
 *
 *   OTA Flag = OTA_REQUEST (this ECU)  -> stay, Programming session
 *   App Header + CRC + vectors OK      -> jump to App
 *   otherwise                          -> stay, Default session, wait for tester
 *
 *   The OTA Flag is cleared only
 *     a) by FF01 after the new App Header was written, or
 *     b) by Boot_ReleaseToApp() when the tester leaves programming (10 01 / S3 timeout)
 *        while the App is still valid (e.g. 10 02 sent but erase never started).
 *   With an invalid App the flag is kept -> OTA can be retried after power loss.
 */
#include "Boot_Ctrl.h"
#include "BootIf.h"
#include "Flash_Layout.h"
#include "Ecu_Cfg.h"
#ifndef HOST_TEST
#include "Can.h"
#include "Gpt.h"
#include "Cpu.h"
#include "Stm32f103_Reg.h"
#endif

Boot_DecisionType Boot_Decide(void)
{
    if (BootIf_IsProgRequested((uint8)ECU_ID) == TRUE) {
        return BOOT_DECISION_STAY_PROG;
    }
    if (BootIf_CheckApp((uint8)ECU_ID) == BOOTIF_APP_OK) {
        return BOOT_DECISION_JUMP_APP;
    }
    return BOOT_DECISION_STAY_NO_APP;
}

boolean Boot_WindowHold(uint8 activeSession)
{
    return (activeSession == 0x02u) ? TRUE : FALSE;        /* DCM_PROGRAMMING_SESSION */
}

boolean Boot_ReleaseToApp(void)
{
    if (BootIf_CheckApp((uint8)ECU_ID) == BOOTIF_APP_OK) {
        (void)BootIf_ClearProgRequest();
        return TRUE;
    }
    return FALSE;
}

#ifndef HOST_TEST
void Boot_JumpToApp(void)
{
    uint32 appSp    = *(volatile const uint32 *)(APP_START_ADDR + 0u);
    uint32 appReset = *(volatile const uint32 *)(APP_START_ADDR + 4u);
    uint32 i;

    /* 1. Stop everything that can raise an interrupt */
    Cpu_DisableIrq();
    Can_DeInit();
    Gpt_DeInit();
    for (i = 0u; i < 3u; i++) {
        NVIC_ICER(i) = 0xFFFFFFFFu;
        NVIC_ICPR(i) = 0xFFFFFFFFu;
    }

    /* 2. Vector table of the App */
    SCB->VTOR = APP_START_ADDR;
    Cpu_Dsb();
    Cpu_Isb();

    /* 3. Interrupts on again (nothing enabled in NVIC), App starts with PRIMASK = 0.
     *    MSP switch + branch in one asm block: no stack access after MSP changes. */
    Cpu_EnableIrq();
    __asm volatile ("msr msp, %0 \n"
                    "bx  %1      \n" :: "r" (appSp), "r" (appReset) : "memory");

    for (;;) { }
}
#endif
