/**
 * @file    Dio.h
 * @brief   DIO driver (AUTOSAR Dio, simplified). ChannelType = ESP32 GPIO number.
 *          Pin direction is configured by Port_Init().
 */
#ifndef DIO_H
#define DIO_H

#include "Std_Types.h"

typedef uint8 Dio_ChannelType;
typedef uint8 Dio_LevelType;

#include "Dio_Cfg.h"

void          Dio_WriteChannel(Dio_ChannelType ch, Dio_LevelType level);
Dio_LevelType Dio_ReadChannel(Dio_ChannelType ch);

#endif
