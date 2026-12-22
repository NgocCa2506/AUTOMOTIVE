/**
 * @file    Cdd_Ina219_I2c.c
 * @brief   I2C1 master (RM0008 26.3.3), register level.
 *          - Bus recovery (up to 9 SCL clocks + STOP) before enabling the peripheral:
 *            fixes "BUSY stuck" after a reset in the middle of a transfer.
 *          - 2-byte read uses the POS/ACK sequence of the reference manual.
 */
#include "Cdd_Ina219_I2c.h"
#include "Port.h"
#include "Dio.h"
#include "Mcu.h"
#include "Gpt.h"
#include "Cpu.h"
#include "Stm32f103_Reg.h"

#define I2C_TIMEOUT_MS 5u

static void I2c_ShortDelay(void)
{
    volatile uint32 i;
    for (i = 0u; i < 200u; i++) { }     /* ~5 us @ 72 MHz */
}

static void I2c_BusRecovery(void)
{
    uint8 i;
    Dio_WriteChannel(DIO_CH_I2C_SCL, STD_HIGH);
    Dio_WriteChannel(DIO_CH_I2C_SDA, STD_HIGH);
    Port_SetPinMode(DIO_CH_I2C_SCL, PORT_MODE_OUT_OD_2MHZ);
    Port_SetPinMode(DIO_CH_I2C_SDA, PORT_MODE_OUT_OD_2MHZ);
    I2c_ShortDelay();
    for (i = 0u; (i < 9u) && (Dio_ReadChannel(DIO_CH_I2C_SDA) == STD_LOW); i++) {
        Dio_WriteChannel(DIO_CH_I2C_SCL, STD_LOW);  I2c_ShortDelay();
        Dio_WriteChannel(DIO_CH_I2C_SCL, STD_HIGH); I2c_ShortDelay();
    }
    /* STOP condition: SDA low -> high while SCL high */
    Dio_WriteChannel(DIO_CH_I2C_SDA, STD_LOW);  I2c_ShortDelay();
    Dio_WriteChannel(DIO_CH_I2C_SCL, STD_HIGH); I2c_ShortDelay();
    Dio_WriteChannel(DIO_CH_I2C_SDA, STD_HIGH); I2c_ShortDelay();
}

void Cdd_Ina219_I2c_Init(void)
{
    uint32 pclk1 = Mcu_GetApb1Freq();
    uint32 freqMhz = pclk1 / 1000000u;

    I2c_BusRecovery();
    Port_SetPinMode(DIO_CH_I2C_SCL, PORT_MODE_AF_OD_50MHZ);
    Port_SetPinMode(DIO_CH_I2C_SDA, PORT_MODE_AF_OD_50MHZ);

    RCC->APB1ENR  |= RCC_APB1ENR_I2C1EN;
    RCC->APB1RSTR |= RCC_APB1RSTR_I2C1RST;
    RCC->APB1RSTR &= ~RCC_APB1RSTR_I2C1RST;

    I2C1->CR1   = I2C_CR1_SWRST;
    I2C1->CR1   = 0u;
    I2C1->CR2   = freqMhz;
    I2C1->CCR   = pclk1 / (2u * 100000u);    /* standard mode 100 kHz */
    I2C1->TRISE = freqMhz + 1u;              /* 1000 ns max rise time */
    I2C1->CR1   = I2C_CR1_PE;
}

/* Wait until (SR1 & flag) != 0. Fails on timeout or NACK / bus error. */
static Std_ReturnType I2c_WaitSr1(uint32 flag)
{
    uint32 start = Gpt_GetTickMs();
    while ((I2C1->SR1 & flag) == 0u) {
        if ((I2C1->SR1 & (I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO)) != 0u) { return E_NOT_OK; }
        if ((uint32)(Gpt_GetTickMs() - start) > I2C_TIMEOUT_MS) { return E_NOT_OK; }
    }
    return E_OK;
}

static void I2c_Abort(void)
{
    I2C1->CR1 |= I2C_CR1_STOP;
    I2C1->SR1 = 0u;                          /* clear AF/BERR/ARLO */
    I2C1->CR1 &= ~I2C_CR1_POS;
    if ((I2C1->SR2 & I2C_SR2_BUSY) != 0u) {  /* still stuck -> full re-init */
        Cdd_Ina219_I2c_Init();
    }
}

static Std_ReturnType I2c_StartAddr(uint8 addr7, boolean read)
{
    I2C1->CR1 |= I2C_CR1_START;
    if (I2c_WaitSr1(I2C_SR1_SB) != E_OK) { return E_NOT_OK; }
    I2C1->DR = ((uint32)addr7 << 1) | ((read == TRUE) ? 1u : 0u);
    return I2c_WaitSr1(I2C_SR1_ADDR);
}

Std_ReturnType Cdd_Ina219_I2c_WriteReg16(uint8 addr7, uint8 reg, uint16 value)
{
    Std_ReturnType ret = I2c_StartAddr(addr7, FALSE);
    if (ret == E_OK) {
        (void)I2C1->SR1; (void)I2C1->SR2;    /* clear ADDR */
        I2C1->DR = reg;
        ret = I2c_WaitSr1(I2C_SR1_TXE);
    }
    if (ret == E_OK) { I2C1->DR = (uint8)(value >> 8); ret = I2c_WaitSr1(I2C_SR1_TXE); }
    if (ret == E_OK) { I2C1->DR = (uint8)value;        ret = I2c_WaitSr1(I2C_SR1_BTF); }
    if (ret == E_OK) { I2C1->CR1 |= I2C_CR1_STOP; }
    else             { I2c_Abort(); }
    return ret;
}

Std_ReturnType Cdd_Ina219_I2c_ReadReg16(uint8 addr7, uint8 reg, uint16 *value)
{
    Std_ReturnType ret;
    uint8 b0, b1;
    uint32 pm;

    /* 1. Register pointer */
    ret = I2c_StartAddr(addr7, FALSE);
    if (ret == E_OK) {
        (void)I2C1->SR1; (void)I2C1->SR2;
        I2C1->DR = reg;
        ret = I2c_WaitSr1(I2C_SR1_BTF);
    }
    /* 2. Repeated START + read 2 bytes (RM0008: N = 2 sequence) */
    if (ret == E_OK) {
        I2C1->CR1 |= I2C_CR1_ACK | I2C_CR1_POS;
        ret = I2c_StartAddr(addr7, TRUE);
    }
    if (ret == E_OK) {
        pm = Cpu_GetPrimask(); Cpu_DisableIrq();
        I2C1->CR1 &= ~I2C_CR1_ACK;           /* ACK low (POS high) BEFORE clearing ADDR */
        (void)I2C1->SR1; (void)I2C1->SR2;    /* clear ADDR */
        Cpu_SetPrimask(pm);
        ret = I2c_WaitSr1(I2C_SR1_BTF);
    }
    if (ret == E_OK) {
        pm = Cpu_GetPrimask(); Cpu_DisableIrq();
        I2C1->CR1 |= I2C_CR1_STOP;
        b0 = (uint8)I2C1->DR;
        b1 = (uint8)I2C1->DR;
        Cpu_SetPrimask(pm);
        I2C1->CR1 &= ~I2C_CR1_POS;
        *value = (uint16)(((uint16)b0 << 8) | b1);
    } else {
        I2c_Abort();
    }
    return ret;
}
