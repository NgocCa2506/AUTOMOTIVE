/**
 * @file    startup_stm32f103.c
 * @brief   [project-specific] Vector table + Reset_Handler in C (no CMSIS).
 *          Shared by Bootloader, Application and test images; the linker script
 *          decides the address.
 */
#include "Std_Types.h"

extern uint32 _sidata, _sdata, _edata, _sbss, _ebss, _estack;
extern int main(void);

void Reset_Handler(void);
void Default_Handler(void);

#define WEAK_ALIAS __attribute__((weak, alias("Default_Handler")))
void NMI_Handler(void)                  WEAK_ALIAS;
void HardFault_Handler(void)            WEAK_ALIAS;
void MemManage_Handler(void)            WEAK_ALIAS;
void BusFault_Handler(void)             WEAK_ALIAS;
void UsageFault_Handler(void)           WEAK_ALIAS;
void SVC_Handler(void)                  WEAK_ALIAS;
void DebugMon_Handler(void)             WEAK_ALIAS;
void PendSV_Handler(void)               WEAK_ALIAS;
void SysTick_Handler(void)              WEAK_ALIAS;
void USB_LP_CAN1_RX0_IRQHandler(void)   WEAK_ALIAS;
void CAN1_RX1_IRQHandler(void)          WEAK_ALIAS;
void CAN1_SCE_IRQHandler(void)          WEAK_ALIAS;

typedef void (*Vector_Type)(void);

__attribute__((section(".isr_vector"), used))
const Vector_Type Vector_Table[16 + 43] = {
    (Vector_Type)(&_estack),
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    MemManage_Handler,
    BusFault_Handler,
    UsageFault_Handler,
    0, 0, 0, 0,
    SVC_Handler,
    DebugMon_Handler,
    0,
    PendSV_Handler,
    SysTick_Handler,
    /* IRQ 0..19 */
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    USB_LP_CAN1_RX0_IRQHandler,     /* 20 */
    CAN1_RX1_IRQHandler,            /* 21 */
    CAN1_SCE_IRQHandler,            /* 22 */
    /* IRQ 23..42 */
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
};

void Reset_Handler(void)
{
    uint32 *src = &_sidata;
    uint32 *dst = &_sdata;

    while (dst < &_edata) { *dst++ = *src++; }
    for (dst = &_sbss; dst < &_ebss; ) { *dst++ = 0u; }

    (void)main();
    for (;;) { }
}

/* Unexpected interrupt / fault: wait for the IWDG to reset the ECU */
void Default_Handler(void)
{
    for (;;) { }
}
