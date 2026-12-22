/**
 * @file    Dio_Cfg.h
 * @brief   DIO channels of the gateway (channel = ESP32 GPIO number).
 */
#ifndef DIO_CFG_H
#define DIO_CFG_H

#include "Gw_Cfg.h"

#define DIO_CH_ECU_RELAY   ((Dio_ChannelType)GW_RELAY_PIN)
#define DIO_CH_LED         ((Dio_ChannelType)GW_LED_PIN)   /* on-board LED, active high */

#endif
