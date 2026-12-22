/**
 * @file    Port_Cfg.c
 * @brief   Pin configuration.
 *          Bootloader / tester: LED, CAN, CS lines high (no sensor selected).
 *          Application: + SPI1 (MCU1/3), IR input (MCU1/3).
 *          MCU2 I2C pins (PB6/PB7) are configured by Cdd_Ina219 (needs bus recovery first).
 */
#include "Port.h"

static const Port_PinConfigType Port_Pins[] = {
    { DIO_CH_LED,                   PORT_MODE_OUT_PP_2MHZ,  STD_HIGH },  /* LED off          */
    { DIO_CHANNEL(DIO_PORT_B, 8u),  PORT_MODE_IN_PULL,      STD_HIGH },  /* CAN_RX (remap)   */
    { DIO_CHANNEL(DIO_PORT_B, 9u),  PORT_MODE_AF_PP_50MHZ,  STD_HIGH },  /* CAN_TX (remap)   */
#if (ECU_NUM_BMP280 > 0u)
    { DIO_CH_BMP1_CS,               PORT_MODE_OUT_PP_50MHZ, STD_HIGH },  /* not selected     */
    { DIO_CH_BMP2_CS,               PORT_MODE_OUT_PP_50MHZ, STD_HIGH },
  #if defined(BUILD_APP)
    { DIO_CHANNEL(DIO_PORT_A, 5u),  PORT_MODE_AF_PP_50MHZ,  STD_LOW  },  /* SPI1_SCK         */
    { DIO_CHANNEL(DIO_PORT_A, 6u),  PORT_MODE_IN_FLOATING,  STD_LOW  },  /* SPI1_MISO (SDO)  */
    { DIO_CHANNEL(DIO_PORT_A, 7u),  PORT_MODE_AF_PP_50MHZ,  STD_LOW  },  /* SPI1_MOSI (SDA)  */
  #endif
#endif
#if (ECU_HAS_IR == 1u)
    { DIO_CH_IR,                    PORT_MODE_IN_PULL,      STD_HIGH },  /* LM393 DO pull-up */
#endif
};

const Port_ConfigType Port_Config = {
    Port_Pins,
    (uint8)(sizeof(Port_Pins) / sizeof(Port_Pins[0]))
};
