/**
 * @file    Dio.c
 * @brief   DIO driver - BSRR/BRR atomic access.
 */
#include "Dio.h"
#include "Stm32f103_Reg.h"

static GPIO_Type *Dio_GetPort(Dio_ChannelType ch)
{
    static GPIO_Type * const ports[3] = { GPIOA, GPIOB, GPIOC };
    return ports[(ch >> 4) & 0x3u];
}

Dio_LevelType Dio_ReadChannel(Dio_ChannelType ch)
{
    return ((Dio_GetPort(ch)->IDR & (1u << (ch & 0xFu))) != 0u) ? STD_HIGH : STD_LOW;
}

void Dio_WriteChannel(Dio_ChannelType ch, Dio_LevelType level)
{
    uint32 mask = 1u << (ch & 0xFu);
    if (level == STD_HIGH) { Dio_GetPort(ch)->BSRR = mask; }
    else                   { Dio_GetPort(ch)->BRR  = mask; }
}

Dio_LevelType Dio_FlipChannel(Dio_ChannelType ch)
{
    GPIO_Type *p = Dio_GetPort(ch);
    uint32 mask = 1u << (ch & 0xFu);
    Dio_LevelType newLevel = ((p->ODR & mask) != 0u) ? STD_LOW : STD_HIGH;
    Dio_WriteChannel(ch, newLevel);
    return newLevel;
}
