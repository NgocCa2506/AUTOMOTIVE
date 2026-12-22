/**
 * @file    Stm32f103_Reg.h
 * @brief   [project-specific] Register map for STM32F103C8 (RM0008).
 *          Written by hand so the project has no dependency on CMSIS/HAL.
 *          Only the peripherals used by this project are defined.
 */
#ifndef STM32F103_REG_H
#define STM32F103_REG_H

#include "Std_Types.h"

#define REG32(addr)   (*(volatile uint32 *)(addr))

/* ---------------------------------------------------------------- RCC */
typedef struct {
    volatile uint32 CR, CFGR, CIR, APB2RSTR, APB1RSTR, AHBENR, APB2ENR, APB1ENR, BDCR, CSR;
} RCC_Type;
#define RCC                 ((RCC_Type *)0x40021000u)

#define RCC_CR_HSION        (1u << 0)
#define RCC_CR_HSIRDY       (1u << 1)
#define RCC_CR_HSEON        (1u << 16)
#define RCC_CR_HSERDY       (1u << 17)
#define RCC_CR_PLLON        (1u << 24)
#define RCC_CR_PLLRDY       (1u << 25)

#define RCC_CFGR_SW_MSK     (3u << 0)
#define RCC_CFGR_SW_PLL     (2u << 0)
#define RCC_CFGR_SWS_MSK    (3u << 2)
#define RCC_CFGR_SWS_PLL    (2u << 2)
#define RCC_CFGR_HPRE_MSK   (0xFu << 4)
#define RCC_CFGR_PPRE1_MSK  (7u << 8)
#define RCC_CFGR_PPRE1_DIV2 (4u << 8)
#define RCC_CFGR_PPRE2_MSK  (7u << 11)
#define RCC_CFGR_PLLSRC     (1u << 16)
#define RCC_CFGR_PLLXTPRE   (1u << 17)
#define RCC_CFGR_PLLMUL_MSK (0xFu << 18)
#define RCC_CFGR_PLLMUL(x)  ((uint32)((x) - 2u) << 18)

#define RCC_APB2ENR_AFIOEN  (1u << 0)
#define RCC_APB2ENR_IOPAEN  (1u << 2)
#define RCC_APB2ENR_IOPBEN  (1u << 3)
#define RCC_APB2ENR_IOPCEN  (1u << 4)
#define RCC_APB2ENR_SPI1EN  (1u << 12)
#define RCC_APB2RSTR_SPI1RST (1u << 12)

#define RCC_APB1ENR_I2C1EN  (1u << 21)
#define RCC_APB1ENR_CAN1EN  (1u << 25)
#define RCC_APB1ENR_BKPEN   (1u << 27)
#define RCC_APB1ENR_PWREN   (1u << 28)
#define RCC_APB1RSTR_I2C1RST (1u << 21)
#define RCC_APB1RSTR_CAN1RST (1u << 25)

#define RCC_CSR_RMVF        (1u << 24)
#define RCC_CSR_PINRSTF     (1u << 26)
#define RCC_CSR_PORRSTF     (1u << 27)
#define RCC_CSR_SFTRSTF     (1u << 28)
#define RCC_CSR_IWDGRSTF    (1u << 29)

/* -------------------------------------------------------- PWR / BKP */
#define PWR_CR              REG32(0x40007000u)
#define PWR_CR_DBP          (1u << 8)
#define BKP_DR(n)           REG32(0x40006C00u + ((uint32)(n) * 4u))   /* n = 1..10, 16 bit */

/* -------------------------------------------------------------- FLASH */
typedef struct {
    volatile uint32 ACR, KEYR, OPTKEYR, SR, CR, AR, RESERVED, OBR, WRPR;
} FLASH_Type;
#define FLASH               ((FLASH_Type *)0x40022000u)

#define FLASH_ACR_LATENCY_MSK (7u << 0)
#define FLASH_ACR_LATENCY_2 (2u << 0)
#define FLASH_ACR_PRFTBE    (1u << 4)
#define FLASH_KEY1          0x45670123u
#define FLASH_KEY2          0xCDEF89ABu
#define FLASH_SR_BSY        (1u << 0)
#define FLASH_SR_PGERR      (1u << 2)
#define FLASH_SR_WRPRTERR   (1u << 4)
#define FLASH_SR_EOP        (1u << 5)
#define FLASH_CR_PG         (1u << 0)
#define FLASH_CR_PER        (1u << 1)
#define FLASH_CR_STRT       (1u << 6)
#define FLASH_CR_LOCK       (1u << 7)

/* --------------------------------------------------------------- GPIO */
typedef struct {
    volatile uint32 CRL, CRH, IDR, ODR, BSRR, BRR, LCKR;
} GPIO_Type;
#define GPIOA               ((GPIO_Type *)0x40010800u)
#define GPIOB               ((GPIO_Type *)0x40010C00u)
#define GPIOC               ((GPIO_Type *)0x40011000u)

/* --------------------------------------------------------------- AFIO */
typedef struct {
    volatile uint32 EVCR, MAPR, EXTICR[4], RESERVED, MAPR2;
} AFIO_Type;
#define AFIO                ((AFIO_Type *)0x40010000u)
#define AFIO_MAPR_CAN_REMAP_MSK   (3u << 13)
#define AFIO_MAPR_CAN_REMAP_PB8_9 (2u << 13)   /* CAN_RX=PB8, CAN_TX=PB9 */

/* ---------------------------------------------------------------- CAN */
typedef struct { volatile uint32 TIR, TDTR, TDLR, TDHR; } CAN_TxMailBox_Type;
typedef struct { volatile uint32 RIR, RDTR, RDLR, RDHR; } CAN_FIFOMailBox_Type;
typedef struct { volatile uint32 FR1, FR2; } CAN_Filter_Type;
typedef struct {
    volatile uint32 MCR, MSR, TSR, RF0R, RF1R, IER, ESR, BTR;
    uint32 RESERVED0[88];
    CAN_TxMailBox_Type   sTxMailBox[3];
    CAN_FIFOMailBox_Type sFIFOMailBox[2];
    uint32 RESERVED1[12];
    volatile uint32 FMR, FM1R;
    uint32 RESERVED2;
    volatile uint32 FS1R;
    uint32 RESERVED3;
    volatile uint32 FFA1R;
    uint32 RESERVED4;
    volatile uint32 FA1R;
    uint32 RESERVED5[8];
    CAN_Filter_Type sFilterRegister[14];
} CAN_Type;
#define CAN1                ((CAN_Type *)0x40006400u)

#define CAN_MCR_INRQ        (1u << 0)
#define CAN_MCR_TXFP        (1u << 2)
#define CAN_MCR_ABOM        (1u << 6)
#define CAN_MSR_INAK        (1u << 0)
#define CAN_TSR_RQCP0       (1u << 0)
#define CAN_TSR_TXOK0       (1u << 1)
#define CAN_TSR_RQCP1       (1u << 8)
#define CAN_TSR_TXOK1       (1u << 9)
#define CAN_TSR_RQCP2       (1u << 16)
#define CAN_TSR_TXOK2       (1u << 17)
#define CAN_TSR_TME0        (1u << 26)
#define CAN_TSR_TME1        (1u << 27)
#define CAN_TSR_TME2        (1u << 28)
#define CAN_RF0R_FMP0_MSK   (3u << 0)
#define CAN_RF0R_FOVR0      (1u << 4)
#define CAN_RF0R_RFOM0      (1u << 5)
#define CAN_IER_FMPIE0      (1u << 1)
#define CAN_ESR_BOFF        (1u << 2)
#define CAN_TIR_TXRQ        (1u << 0)
#define CAN_RIR_IDE         (1u << 2)
#define CAN_RIR_RTR         (1u << 1)
#define CAN_FMR_FINIT       (1u << 0)
#define CAN_BTR_LBKM        (1u << 30)
#define CAN_BTR_SILM        (1u << 31)

/* ---------------------------------------------------------------- SPI */
typedef struct {
    volatile uint32 CR1, CR2, SR, DR, CRCPR, RXCRCR, TXCRCR, I2SCFGR, I2SPR;
} SPI_Type;
#define SPI1                ((SPI_Type *)0x40013000u)
#define SPI_CR1_MSTR        (1u << 2)
#define SPI_CR1_BR(x)       ((uint32)(x) << 3)
#define SPI_CR1_SPE         (1u << 6)
#define SPI_CR1_SSI         (1u << 8)
#define SPI_CR1_SSM         (1u << 9)
#define SPI_SR_RXNE         (1u << 0)
#define SPI_SR_TXE          (1u << 1)
#define SPI_SR_BSY          (1u << 7)

/* ---------------------------------------------------------------- I2C */
typedef struct {
    volatile uint32 CR1, CR2, OAR1, OAR2, DR, SR1, SR2, CCR, TRISE;
} I2C_Type;
#define I2C1                ((I2C_Type *)0x40005400u)
#define I2C_CR1_PE          (1u << 0)
#define I2C_CR1_START       (1u << 8)
#define I2C_CR1_STOP        (1u << 9)
#define I2C_CR1_ACK         (1u << 10)
#define I2C_CR1_POS         (1u << 11)
#define I2C_CR1_SWRST       (1u << 15)
#define I2C_SR1_SB          (1u << 0)
#define I2C_SR1_ADDR        (1u << 1)
#define I2C_SR1_BTF         (1u << 2)
#define I2C_SR1_TXE         (1u << 7)
#define I2C_SR1_BERR        (1u << 8)
#define I2C_SR1_ARLO        (1u << 9)
#define I2C_SR1_AF          (1u << 10)
#define I2C_SR2_BUSY        (1u << 1)

/* --------------------------------------------------------------- IWDG */
typedef struct {
    volatile uint32 KR, PR, RLR, SR;
} IWDG_Type;
#define IWDG                ((IWDG_Type *)0x40003000u)

/* ------------------------------------------------------- Cortex-M3 core */
typedef struct {
    volatile uint32 CTRL, LOAD, VAL, CALIB;
} SysTick_Type;
#define SYSTICK             ((SysTick_Type *)0xE000E010u)
#define SYSTICK_CTRL_ENABLE    (1u << 0)
#define SYSTICK_CTRL_TICKINT   (1u << 1)
#define SYSTICK_CTRL_CLKSOURCE (1u << 2)

typedef struct {
    volatile uint32 CPUID, ICSR, VTOR, AIRCR, SCR, CCR;
    volatile uint8  SHP[12];
    volatile uint32 SHCSR;
} SCB_Type;
#define SCB                 ((SCB_Type *)0xE000ED00u)
#define SCB_AIRCR_VECTKEY   (0x05FAu << 16)
#define SCB_AIRCR_PRIGROUP_MSK (7u << 8)
#define SCB_AIRCR_SYSRESETREQ (1u << 2)
#define SCB_ICSR_PENDSTCLR  (1u << 25)

#define NVIC_ISER(n)        REG32(0xE000E100u + ((uint32)(n) * 4u))
#define NVIC_ICER(n)        REG32(0xE000E180u + ((uint32)(n) * 4u))
#define NVIC_ICPR(n)        REG32(0xE000E280u + ((uint32)(n) * 4u))
#define NVIC_IPR_BYTE(irq)  (*(volatile uint8 *)(0xE000E400u + (uint32)(irq)))

#define DBGMCU_CR           REG32(0xE0042004u)
#define DBGMCU_CR_IWDG_STOP (1u << 8)

/* IRQ numbers (STM32F103 medium density) */
#define IRQN_USB_LP_CAN1_RX0  20u

#endif /* STM32F103_REG_H */
