/**
 * @file    Tester_Main.c
 * @brief   [TEST ONLY] Standalone OTA tester image @0x08000000 (board B).
 *          LED: 4 Hz running (~20 s), 1 Hz PASS, N blinks + pause = step N failed,
 *          ON = CAN init failed.
 */
#include "Std_Types.h"
#include "Ecu_Cfg.h"
#include "Mcu.h"
#include "Port.h"
#include "Dio.h"
#include "Gpt.h"
#include "Wdg.h"
#include "Can.h"
#include "CanIf.h"
#include "Tst_Uds.h"
#include "Tst_Led.h"
#include "Ota_Tester.h"
#include "Lib.h"

int main(void)
{
    uint32 last1ms, last10ms;

    Mcu_Init();
    Wdg_Init();
    Port_Init(&Port_Config);
    Gpt_Init();

    if (CanIf_Init() != E_OK) {
        Dio_WriteChannel(DIO_CH_LED, STD_LOW);
        for (;;) { Wdg_Trigger(); }
    }
    Tst_Uds_Init();
    Ota_Tester_Init();

    last1ms = last10ms = Gpt_GetTickMs();
    for (;;) {
        uint32 now = Gpt_GetTickMs();
        if (now != last1ms) {
            last1ms = now;
            Can_MainFunction_Write();
            Can_MainFunction_Read();
            Tst_Uds_MainFunction();
            Ota_Tester_MainFunction();
        }
        if (Lib_Elapsed(now, last10ms) >= 10u) {
            last10ms = now;
            Wdg_Trigger();
        }
        Tst_Led_Show(Ota_Tester_GetResult(), Ota_Tester_GetFailedStep(), now);
    }
}
