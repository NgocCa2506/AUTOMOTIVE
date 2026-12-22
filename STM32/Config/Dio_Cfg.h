/**
 * @file    Dio_Cfg.h
 * @brief   Symbolic DIO channels. ECU differences live here only.
 */
#ifndef DIO_CFG_H
#define DIO_CFG_H

#include "Ecu_Cfg.h"

#define DIO_CH_LED          DIO_CHANNEL(DIO_PORT_C, 13u)   /* active low */

#if (ECU_HAS_IR == 1u)
  #define DIO_CH_IR         DIO_CHANNEL(DIO_PORT_B, 7u)    /* LM393 DO, LOW = obstacle */
#endif

#if (ECU_ID == 1)
  #define DIO_CH_BMP1_CS    DIO_CHANNEL(DIO_PORT_A, 4u)
  #define DIO_CH_BMP2_CS    DIO_CHANNEL(DIO_PORT_B, 0u)
#elif (ECU_ID == 3)
  #define DIO_CH_BMP1_CS    DIO_CHANNEL(DIO_PORT_B, 1u)
  #define DIO_CH_BMP2_CS    DIO_CHANNEL(DIO_PORT_A, 3u)
#endif

#if (ECU_HAS_INA219 == 1u)
  #define DIO_CH_I2C_SCL    DIO_CHANNEL(DIO_PORT_B, 6u)
  #define DIO_CH_I2C_SDA    DIO_CHANNEL(DIO_PORT_B, 7u)
#endif

#endif /* DIO_CFG_H */
