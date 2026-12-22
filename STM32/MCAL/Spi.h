/**
 * @file    Spi.h
 * @brief   SPI1 master driver (AUTOSAR Spi simplified to a synchronous
 *          "chip-select + transfer" API, Level 0). Mode 0, 4.5 MHz.
 *          Pins: SCK PA5, MISO PA6 (BMP280 SDO), MOSI PA7 (BMP280 SDA). CS by Dio.
 */
#ifndef SPI_H
#define SPI_H

#include "Std_Types.h"
#include "Dio.h"

void           Spi_Init(void);
Std_ReturnType Spi_Transfer(Dio_ChannelType cs, const uint8 *tx, uint8 *rx, uint16 len);

#endif /* SPI_H */
