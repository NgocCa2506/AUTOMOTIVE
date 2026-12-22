/**
 * @file    Cdd_Ina219_I2c.h
 * @brief   [CDD, project-specific] I2C1 hardware access used only by Cdd_Ina219.
 *          AUTOSAR has no I2C MCAL -> this is NOT an AUTOSAR module.
 *          PB6 SCL, PB7 SDA, 100 kHz, blocking with 5 ms timeouts, bus recovery.
 */
#ifndef CDD_INA219_I2C_H
#define CDD_INA219_I2C_H

#include "Std_Types.h"

void           Cdd_Ina219_I2c_Init(void);
Std_ReturnType Cdd_Ina219_I2c_WriteReg16(uint8 addr7, uint8 reg, uint16 value);
Std_ReturnType Cdd_Ina219_I2c_ReadReg16(uint8 addr7, uint8 reg, uint16 *value);

#endif /* CDD_INA219_I2C_H */
