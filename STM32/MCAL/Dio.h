/**
 * @file    Dio.h
 * @brief   DIO driver. ChannelType = port * 16 + pin.
 */
#ifndef DIO_H
#define DIO_H

#include "Std_Types.h"

typedef uint8 Dio_ChannelType;
typedef uint8 Dio_LevelType;

#define DIO_PORT_A   0u
#define DIO_PORT_B   1u
#define DIO_PORT_C   2u
#define DIO_CHANNEL(port, pin)   ((Dio_ChannelType)(((port) << 4) | (pin)))

#include "Dio_Cfg.h"   /* symbolic channel names (per ECU) */

Dio_LevelType Dio_ReadChannel(Dio_ChannelType ch);
void          Dio_WriteChannel(Dio_ChannelType ch, Dio_LevelType level);
Dio_LevelType Dio_FlipChannel(Dio_ChannelType ch);

#endif /* DIO_H */
