/**
 * @file    IoHwAb.h
 * @brief   I/O Hardware Abstraction (AUTOSAR IoHwAb): ECU power relay.
 */
#ifndef IOHWAB_H
#define IOHWAB_H

#include "Std_Types.h"

void    IoHwAb_Init(void);
void    IoHwAb_SetEcuPower(boolean on);
boolean IoHwAb_GetEcuPower(void);

#endif
