/**
 * @file    Spi.c
 * @brief   SPI1, software NSS (CS by Dio). APB2 72 MHz / 16 = 4.5 MHz
 *          (BMP280 max 10 MHz, safe with jumper wires).
 */
#include "Spi.h"
#include "Stm32f103_Reg.h"

#define SPI_TIMEOUT  10000u

void Spi_Init(void)
{
    RCC->APB2ENR  |= RCC_APB2ENR_SPI1EN;
    RCC->APB2RSTR |= RCC_APB2RSTR_SPI1RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_SPI1RST;
    SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_BR(3u) | SPI_CR1_SSM | SPI_CR1_SSI;  /* CPOL=0, CPHA=0, 8 bit */
    SPI1->CR1 |= SPI_CR1_SPE;
}

static Std_ReturnType Spi_Byte(uint8 out, uint8 *in)
{
    uint32 t = 0u;
    while ((SPI1->SR & SPI_SR_TXE) == 0u)  { if (++t > SPI_TIMEOUT) { return E_NOT_OK; } }
    SPI1->DR = out;
    t = 0u;
    while ((SPI1->SR & SPI_SR_RXNE) == 0u) { if (++t > SPI_TIMEOUT) { return E_NOT_OK; } }
    *in = (uint8)SPI1->DR;
    return E_OK;
}

Std_ReturnType Spi_Transfer(Dio_ChannelType cs, const uint8 *tx, uint8 *rx, uint16 len)
{
    Std_ReturnType ret = E_OK;
    uint16 i;
    uint8  dummy;
    uint32 t = 0u;

    (void)SPI1->DR;                          /* flush stale RX */
    Dio_WriteChannel(cs, STD_LOW);
    for (i = 0u; (i < len) && (ret == E_OK); i++) {
        ret = Spi_Byte((tx != NULL_PTR) ? tx[i] : 0xFFu, (rx != NULL_PTR) ? &rx[i] : &dummy);
    }
    while (((SPI1->SR & SPI_SR_BSY) != 0u) && (++t < SPI_TIMEOUT)) { }
    Dio_WriteChannel(cs, STD_HIGH);
    return ret;
}
