/**
 * @file    Cdd_Ina219.h
 * @brief   [CDD, project-specific] INA219 driver (MCU2), I2C addr 0x40, shunt 0.1 ohm.
 *          32 V range, PGA /8 (+/-320 mV), 12 bit, Current_LSB = 0.1 mA, Power_LSB = 2 mW.
 */
#ifndef CDD_INA219_H
#define CDD_INA219_H

#include "Std_Types.h"

#define CDD_INA219_ADDR    0x40u    /* A0 = A1 = GND */
#define CDD_INA219_CONFIG  0x399Fu  /* BRNG 32V, PGA /8, BADC/SADC 12 bit, shunt+bus continuous */
#define CDD_INA219_CAL     4096u    /* 0.04096 / (0.1 mA * 0.1 ohm) */

typedef struct {
    uint16 busMv;
    sint16 currentMa;
    uint16 powerMw;
} Cdd_Ina219_DataType;

void           Cdd_Ina219_Init(void);              /* I2C + device */
Std_ReturnType Cdd_Ina219_InitDevice(void);        /* (re)init device */
boolean        Cdd_Ina219_IsReady(void);
Std_ReturnType Cdd_Ina219_Read(Cdd_Ina219_DataType *d);

#endif /* CDD_INA219_H */
