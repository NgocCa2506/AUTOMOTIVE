/**
 * @file    Cdd_Bmp280.c
 * @brief   SPI protocol: read = reg | 0x80 (auto-increment), write = reg & 0x7F, value.
 *          Compensation: Bosch BST-BMP280-DS001 section 3.11.3 (integer, 64-bit pressure).
 *
 *          Both BMP280 power up in I2C mode and switch to SPI on the first CS falling
 *          edge. While one device is used, the other one (still in I2C mode) could
 *          disturb MOSI/MISO -> Cdd_Bmp280_Init() pulses BOTH CS lines first.
 */
#include "Cdd_Bmp280.h"
#include "Spi.h"
#include "Dio.h"
#include "Gpt.h"

#define REG_CALIB     0x88u
#define REG_ID        0xD0u
#define REG_RESET     0xE0u
#define REG_CTRL_MEAS 0xF4u
#define REG_CONFIG    0xF5u
#define REG_PRESS_MSB 0xF7u

#define CFG_CONFIG    0x48u   /* t_sb 125 ms (010), filter x4 (010), spi3w off      */
#define CFG_CTRL_MEAS 0x2Fu   /* osrs_t x1 (001), osrs_p x4 (011), normal mode (11) */

typedef struct {
    boolean initialized;
    uint16 T1; sint16 T2, T3;
    uint16 P1; sint16 P2, P3, P4, P5, P6, P7, P8, P9;
} Cdd_Bmp280_DevType;

static Cdd_Bmp280_DevType bmp_dev[CDD_BMP280_NUM_DEV];
static const Dio_ChannelType bmp_cs[CDD_BMP280_NUM_DEV] = { DIO_CH_BMP1_CS, DIO_CH_BMP2_CS };

static Std_ReturnType Bmp_ReadRegs(uint8 idx, uint8 reg, uint8 *buf, uint8 len)
{
    uint8 tx[25];
    uint8 rx[25];
    uint8 i;
    if (len > 24u) { return E_NOT_OK; }
    tx[0] = (uint8)(reg | 0x80u);
    for (i = 1u; i <= len; i++) { tx[i] = 0xFFu; }
    if (Spi_Transfer(bmp_cs[idx], tx, rx, (uint16)(len + 1u)) != E_OK) { return E_NOT_OK; }
    for (i = 0u; i < len; i++) { buf[i] = rx[i + 1u]; }
    return E_OK;
}

static Std_ReturnType Bmp_WriteReg(uint8 idx, uint8 reg, uint8 val)
{
    uint8 tx[2];
    tx[0] = (uint8)(reg & 0x7Fu);
    tx[1] = val;
    return Spi_Transfer(bmp_cs[idx], tx, NULL_PTR, 2u);
}

static boolean Bmp_IdOk(uint8 id)
{
    return ((id == CDD_BMP280_ID_BMP280) || (id == CDD_BMP280_ID_BME280)) ? TRUE : FALSE;
}

static uint16 U16LE(const uint8 *p) { return (uint16)((uint16)p[0] | ((uint16)p[1] << 8)); }

void Cdd_Bmp280_Init(void)
{
    uint8 i;
    Spi_Init();
    /* Put every device into SPI mode before talking to any of them */
    for (i = 0u; i < CDD_BMP280_NUM_DEV; i++) {
        Dio_WriteChannel(bmp_cs[i], STD_LOW);
        Dio_WriteChannel(bmp_cs[i], STD_HIGH);
    }
    for (i = 0u; i < CDD_BMP280_NUM_DEV; i++) {
        (void)Cdd_Bmp280_InitDevice(i);
    }
}

Std_ReturnType Cdd_Bmp280_InitDevice(uint8 idx)
{
    Cdd_Bmp280_DevType *d;
    uint8 id = 0u;
    uint8 c[24];

    if (idx >= CDD_BMP280_NUM_DEV) { return E_NOT_OK; }
    d = &bmp_dev[idx];
    d->initialized = FALSE;

    if ((Bmp_ReadRegs(idx, REG_ID, &id, 1u) != E_OK) || (Bmp_IdOk(id) == FALSE)) { return E_NOT_OK; }
    (void)Bmp_WriteReg(idx, REG_RESET, 0xB6u);
    Gpt_DelayMs(3u);                                       /* start-up time 2 ms */
    if (Bmp_ReadRegs(idx, REG_CALIB, c, 24u) != E_OK) { return E_NOT_OK; }

    d->T1 = U16LE(&c[0]);  d->T2 = (sint16)U16LE(&c[2]);  d->T3 = (sint16)U16LE(&c[4]);
    d->P1 = U16LE(&c[6]);  d->P2 = (sint16)U16LE(&c[8]);  d->P3 = (sint16)U16LE(&c[10]);
    d->P4 = (sint16)U16LE(&c[12]); d->P5 = (sint16)U16LE(&c[14]); d->P6 = (sint16)U16LE(&c[16]);
    d->P7 = (sint16)U16LE(&c[18]); d->P8 = (sint16)U16LE(&c[20]); d->P9 = (sint16)U16LE(&c[22]);
    if ((d->T1 == 0u) || (d->P1 == 0u) || (d->T1 == 0xFFFFu)) { return E_NOT_OK; }   /* bus garbage */

    /* config must be written in sleep mode (right after reset) */
    if (Bmp_WriteReg(idx, REG_CONFIG, CFG_CONFIG) != E_OK) { return E_NOT_OK; }
    if (Bmp_WriteReg(idx, REG_CTRL_MEAS, CFG_CTRL_MEAS) != E_OK) { return E_NOT_OK; }

    d->initialized = TRUE;
    return E_OK;
}

boolean Cdd_Bmp280_IsReady(uint8 idx)
{
    return ((idx < CDD_BMP280_NUM_DEV) && (bmp_dev[idx].initialized == TRUE)) ? TRUE : FALSE;
}

Std_ReturnType Cdd_Bmp280_Read(uint8 idx, sint32 *tempC100, uint32 *pressPa)
{
    Cdd_Bmp280_DevType *d;
    uint8 id = 0u;
    uint8 r[6];
    sint32 adcT, adcP, var1, var2, tFine;
    sint64 v1, v2, p;

    if (Cdd_Bmp280_IsReady(idx) == FALSE) { return E_NOT_OK; }
    d = &bmp_dev[idx];

    /* chip-id check on every read = wire-break / power-loss detection */
    if ((Bmp_ReadRegs(idx, REG_ID, &id, 1u) != E_OK) || (Bmp_IdOk(id) == FALSE)) {
        d->initialized = FALSE;
        return E_NOT_OK;
    }
    if (Bmp_ReadRegs(idx, REG_PRESS_MSB, r, 6u) != E_OK) { return E_NOT_OK; }

    adcP = (sint32)(((uint32)r[0] << 12) | ((uint32)r[1] << 4) | ((uint32)r[2] >> 4));
    adcT = (sint32)(((uint32)r[3] << 12) | ((uint32)r[4] << 4) | ((uint32)r[5] >> 4));
    if ((adcT == 0x80000) || (adcP == 0x80000)) { return E_NOT_OK; }   /* no conversion yet / device reset */

    /* Temperature */
    var1 = ((((adcT >> 3) - ((sint32)d->T1 << 1))) * (sint32)d->T2) >> 11;
    var2 = (((((adcT >> 4) - (sint32)d->T1) * ((adcT >> 4) - (sint32)d->T1)) >> 12) * (sint32)d->T3) >> 14;
    tFine = var1 + var2;
    *tempC100 = (tFine * 5 + 128) >> 8;

    /* Pressure (64-bit) -> Q24.8 Pa. Left shifts written as multiplications (no UB on
     * negative values); right shifts are arithmetic on GCC/ARM as in the Bosch code. */
    v1 = (sint64)tFine - 128000;
    v2 = v1 * v1 * (sint64)d->P6;
    v2 = v2 + ((v1 * (sint64)d->P5) * 131072);            /* << 17 */
    v2 = v2 + ((sint64)d->P4 * 34359738368LL);            /* << 35 */
    v1 = ((v1 * v1 * (sint64)d->P3) >> 8) + ((v1 * (sint64)d->P2) * 4096);   /* << 12 */
    v1 = ((140737488355328LL + v1) * (sint64)d->P1) >> 33;                    /* 1 << 47 */
    if (v1 == 0) { return E_NOT_OK; }
    p = 1048576 - adcP;
    p = (((p * 2147483648LL) - v2) * 3125) / v1;          /* << 31 */
    v1 = ((sint64)d->P9 * (p >> 13) * (p >> 13)) >> 25;
    v2 = ((sint64)d->P8 * p) >> 19;
    p = ((p + v1 + v2) >> 8) + ((sint64)d->P7 * 16);      /* << 4 */
    *pressPa = (uint32)(p >> 8);
    return E_OK;
}
