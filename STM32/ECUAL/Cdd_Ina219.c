/**
 * @file    Cdd_Ina219.c
 * @brief   INA219 logic. The calibration register is read back on every cycle:
 *          it is cleared by a power loss of the INA219 -> device marked not ready.
 */
#include "Cdd_Ina219.h"
#include "Cdd_Ina219_I2c.h"

#define REG_CONFIG   0x00u
#define REG_BUS      0x02u
#define REG_POWER    0x03u
#define REG_CURRENT  0x04u
#define REG_CALIB    0x05u

static boolean ina_ready = FALSE;

void Cdd_Ina219_Init(void)
{
    Cdd_Ina219_I2c_Init();
    (void)Cdd_Ina219_InitDevice();
}

Std_ReturnType Cdd_Ina219_InitDevice(void)
{
    uint16 rd = 0u;
    ina_ready = FALSE;
    if (Cdd_Ina219_I2c_WriteReg16(CDD_INA219_ADDR, REG_CONFIG, 0x8000u) != E_OK) { return E_NOT_OK; }   /* reset */
    if (Cdd_Ina219_I2c_WriteReg16(CDD_INA219_ADDR, REG_CONFIG, CDD_INA219_CONFIG) != E_OK) { return E_NOT_OK; }
    if (Cdd_Ina219_I2c_WriteReg16(CDD_INA219_ADDR, REG_CALIB, CDD_INA219_CAL) != E_OK) { return E_NOT_OK; }
    if ((Cdd_Ina219_I2c_ReadReg16(CDD_INA219_ADDR, REG_CONFIG, &rd) != E_OK) || (rd != CDD_INA219_CONFIG)) {
        return E_NOT_OK;
    }
    ina_ready = TRUE;
    return E_OK;
}

boolean Cdd_Ina219_IsReady(void)
{
    return ina_ready;
}

Std_ReturnType Cdd_Ina219_Read(Cdd_Ina219_DataType *d)
{
    uint16 bus = 0u, cur = 0u, pwr = 0u, cal = 0u;

    if (ina_ready == FALSE) { return E_NOT_OK; }
    if ((Cdd_Ina219_I2c_ReadReg16(CDD_INA219_ADDR, REG_CALIB, &cal) != E_OK) || (cal != CDD_INA219_CAL)) {
        ina_ready = FALSE;
        return E_NOT_OK;
    }
    if ((Cdd_Ina219_I2c_ReadReg16(CDD_INA219_ADDR, REG_BUS, &bus) != E_OK) ||
        (Cdd_Ina219_I2c_ReadReg16(CDD_INA219_ADDR, REG_CURRENT, &cur) != E_OK) ||
        (Cdd_Ina219_I2c_ReadReg16(CDD_INA219_ADDR, REG_POWER, &pwr) != E_OK)) {
        ina_ready = FALSE;
        return E_NOT_OK;
    }
    d->busMv     = (uint16)((uint32)(bus >> 3) * 4u);          /* LSB 4 mV   */
    d->currentMa = (sint16)((sint16)cur / 10);                 /* LSB 0.1 mA */
    d->powerMw   = (uint16)((uint32)pwr * 2u);                 /* LSB 2 mW   */
    return E_OK;
}
