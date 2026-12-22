/**
 * @file    Tst_Led.c
 * @brief   [TEST ONLY]
 */
#include "Tst_Led.h"
#include "Dio.h"
#include "Lib.h"
#ifndef HOST_TEST
#include "Stm32f103_Reg.h"
#endif

void Tst_Led_Show(Tst_ResultType r, uint8 failedStep, uint32 now)
{
    static uint32 last;
    static uint8  phase;

    if (r == TST_FAILED) {
        uint32 n2 = (uint32)failedStep * 2u;
        uint32 period = (phase < n2) ? 200u : 2000u;
        if (Lib_Elapsed(now, last) >= period) {
            last = now;
            if (phase < n2) {
                Dio_WriteChannel(DIO_CH_LED, ((phase & 1u) == 0u) ? STD_LOW : STD_HIGH);
                phase++;
            } else {
                Dio_WriteChannel(DIO_CH_LED, STD_HIGH);
                phase = 0u;
            }
        }
        return;
    }
    if (Lib_Elapsed(now, last) >= ((r == TST_RUNNING) ? 125u : 500u)) {
        last = now;
        (void)Dio_FlipChannel(DIO_CH_LED);
    }
}

#ifndef HOST_TEST
static void Tst_Bkp_Enable(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_PWREN | RCC_APB1ENR_BKPEN;
    PWR_CR |= PWR_CR_DBP;
}

uint16 Tst_Stage_Read(void)
{
    Tst_Bkp_Enable();
    return (uint16)BKP_DR(1u);
}

void Tst_Stage_Write(uint16 v)
{
    Tst_Bkp_Enable();
    BKP_DR(1u) = v;
}
#endif
