/**
 * @file    IoHwAb.c
 * @brief   LM393 module: DO = LOW when an obstacle is detected (pin with pull-up).
 */
#include "IoHwAb.h"
#include "Ecu_Cfg.h"
#include "Dio.h"

#if (ECU_HAS_IR == 1u)
static uint8 io_irState;
static uint8 io_irCnt;
#endif

void IoHwAb_Init(void)
{
#if (ECU_HAS_IR == 1u)
    io_irState = (Dio_ReadChannel(DIO_CH_IR) == STD_LOW) ? IOHWAB_IR_OBSTACLE : IOHWAB_IR_NONE;
    io_irCnt = 0u;
#endif
}

void IoHwAb_MainFunction(void)
{
#if (ECU_HAS_IR == 1u)
    uint8 raw = (Dio_ReadChannel(DIO_CH_IR) == STD_LOW) ? IOHWAB_IR_OBSTACLE : IOHWAB_IR_NONE;
    if (raw != io_irState) {
        io_irCnt++;
        if (io_irCnt >= IOHWAB_IR_DEBOUNCE) { io_irState = raw; io_irCnt = 0u; }
    } else {
        io_irCnt = 0u;
    }
#endif
}

Std_ReturnType IoHwAb_GetIrState(uint8 *state)
{
#if (ECU_HAS_IR == 1u)
    *state = io_irState;
    return E_OK;
#else
    *state = 0xFFu;
    return E_NOT_OK;
#endif
}
