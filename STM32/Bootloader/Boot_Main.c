/**
 * @file    Boot_Main.c
 * @brief   Bootloader main: 16 KB @ 0x08000000.
 *          LED: 500 ms toggle = waiting for / doing programming (10_BOOTLOADER_16KB.md).
 */
#include "Std_Types.h"
#include "Ecu_Cfg.h"
#include "Mcu.h"
#include "Port.h"
#include "Dio.h"
#include "Gpt.h"
#include "Wdg.h"
#include "Fls.h"
#include "Can.h"
#include "CanIf.h"
#include "CanTp.h"
#include "Dcm.h"
#include "Boot_Dcm.h"
#include "Boot_Ctrl.h"
#include "Lib.h"

int main(void)
{
    Boot_DecisionType decision;
    uint32 last1ms, last10ms, lastLed;

    Mcu_Init();
    Wdg_Init();
    Port_Init(&Port_Config);
    Fls_Init();

    decision = Boot_Decide();

    Gpt_Init();
    (void)CanIf_Init();                        /* on failure: LED still blinks, nothing answers */
    CanTp_Init();
    Boot_Dcm_Init();
    Dcm_Init((decision == BOOT_DECISION_STAY_PROG) ? DCM_PROGRAMMING_SESSION : DCM_DEFAULT_SESSION);

    if (decision == BOOT_DECISION_JUMP_APP) {
        /* Boot window (phase 9): serve UDS for BOOT_WINDOW_MS; "10 02" keeps us here. */
        uint32 start = Gpt_GetTickMs();
        last1ms = start;
        while (Lib_Elapsed(Gpt_GetTickMs(), start) < BOOT_WINDOW_MS) {
            uint32 t = Gpt_GetTickMs();
            if (t != last1ms) {
                last1ms = t;
                Can_MainFunction_Write();
                Can_MainFunction_Read();
                CanTp_MainFunction();
                Dcm_MainFunction();
            }
        }
        if (Boot_WindowHold(Dcm_GetActiveSession()) == FALSE) {
            Boot_JumpToApp();                  /* never returns (deinit Can + Gpt inside) */
        }
        /* held: response 50 02 already queued, continue as programming bootloader */
    }

    last1ms = last10ms = lastLed = Gpt_GetTickMs();
    for (;;) {
        uint32 now = Gpt_GetTickMs();
        if (now != last1ms) {
            last1ms = now;
            Can_MainFunction_Write();          /* TX confirmations first */
            Can_MainFunction_Read();
            CanTp_MainFunction();
            Dcm_MainFunction();                /* 1 ms in Boot: faster download */
        }
        if (Lib_Elapsed(now, last10ms) >= 10u) {
            last10ms = now;
            Wdg_Trigger();
        }
        if (Lib_Elapsed(now, lastLed) >= 500u) {
            lastLed = now;
            (void)Dio_FlipChannel(DIO_CH_LED);
        }
    }
}
