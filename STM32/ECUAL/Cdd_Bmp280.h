/**
 * @file    Cdd_Bmp280.h
 * @brief   [CDD, project-specific] BMP280 driver over SPI1 (2 devices per ECU, MCU1/MCU3).
 *          Normal mode, T x1, P x4, IIR x4, standby 125 ms.
 *          Accepts chip ID 0x58 (BMP280) and 0x60 (BME280 sold as BMP280).
 */
#ifndef CDD_BMP280_H
#define CDD_BMP280_H

#include "Std_Types.h"

#define CDD_BMP280_NUM_DEV     2u
#define CDD_BMP280_ID_BMP280   0x58u
#define CDD_BMP280_ID_BME280   0x60u

void           Cdd_Bmp280_Init(void);                         /* SPI + both devices        */
Std_ReturnType Cdd_Bmp280_InitDevice(uint8 idx);              /* (re)init one device       */
boolean        Cdd_Bmp280_IsReady(uint8 idx);
/* tempC100: 0.01 degC, pressPa: Pa. E_NOT_OK: no device / no conversion yet */
Std_ReturnType Cdd_Bmp280_Read(uint8 idx, sint32 *tempC100, uint32 *pressPa);

#endif /* CDD_BMP280_H */
