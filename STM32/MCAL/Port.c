/**
 * @file    Port.c
 * @brief   PORT driver - CRL/CRH configuration + CAN remap (PB8/PB9).
 */
#include "Port.h"
#include "Stm32f103_Reg.h"

static GPIO_Type *Port_GetPort(Dio_ChannelType ch)
{
    static GPIO_Type * const ports[3] = { GPIOA, GPIOB, GPIOC };
    return ports[(ch >> 4) & 0x3u];
}

void Port_SetPinMode(Dio_ChannelType ch, uint8 mode)
{
    GPIO_Type *p = Port_GetPort(ch);
    uint32 pin = ch & 0xFu;
    volatile uint32 *cr = (pin < 8u) ? &p->CRL : &p->CRH;
    uint32 shift = (pin & 7u) * 4u;
    *cr = (*cr & ~(0xFu << shift)) | ((uint32)(mode & 0xFu) << shift);
}

void Port_Init(const Port_ConfigType *cfg)
{
    uint8 i;

    RCC->APB2ENR |= RCC_APB2ENR_AFIOEN | RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN;

    /* CAN remap 2: CAN_RX = PB8, CAN_TX = PB9.
     * SWJ_CFG bits are write-only and read as 0 -> RMW keeps full SWD/JTAG enabled. */
    AFIO->MAPR = (AFIO->MAPR & ~AFIO_MAPR_CAN_REMAP_MSK) | AFIO_MAPR_CAN_REMAP_PB8_9;

    for (i = 0u; i < cfg->numPins; i++) {
        const Port_PinConfigType *pc = &cfg->pins[i];
        Dio_WriteChannel(pc->channel, pc->initLevel);   /* level first: no glitch */
        Port_SetPinMode(pc->channel, pc->mode);
    }
}
