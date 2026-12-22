/**
 * @file    Port.h
 * @brief   PORT driver: pin mode configuration from Port_Cfg.c.
 */
#ifndef PORT_H
#define PORT_H

#include "Std_Types.h"
#include "Dio.h"

/* STM32F1 CNF[1:0]:MODE[1:0] nibble */
#define PORT_MODE_ANALOG        0x0u
#define PORT_MODE_IN_FLOATING   0x4u
#define PORT_MODE_IN_PULL       0x8u   /* pull-up if initLevel = HIGH, pull-down if LOW */
#define PORT_MODE_OUT_PP_2MHZ   0x2u
#define PORT_MODE_OUT_PP_50MHZ  0x3u
#define PORT_MODE_OUT_OD_2MHZ   0x6u
#define PORT_MODE_AF_PP_50MHZ   0xBu
#define PORT_MODE_AF_OD_50MHZ   0xFu

typedef struct {
    Dio_ChannelType channel;
    uint8           mode;
    Dio_LevelType   initLevel;
} Port_PinConfigType;

typedef struct {
    const Port_PinConfigType *pins;
    uint8                     numPins;
} Port_ConfigType;

extern const Port_ConfigType Port_Config;

void Port_Init(const Port_ConfigType *cfg);
void Port_SetPinMode(Dio_ChannelType ch, uint8 mode);

#endif /* PORT_H */
