/**
 * @file    Port.h
 * @brief   PORT driver (AUTOSAR Port, simplified): direction + initial level of the gateway pins.
 *          CAN pins are handled by the TWAI driver (Can_Init).
 */
#ifndef PORT_H
#define PORT_H

#include "Std_Types.h"

typedef struct {
    uint8 pin;
    uint8 output;       /* 1 = output, 0 = input */
    uint8 initLevel;    /* STD_HIGH / STD_LOW (outputs) */
} Port_PinConfigType;

void Port_Init(void);

#endif
