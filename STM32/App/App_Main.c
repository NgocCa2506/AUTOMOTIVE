/**
 * @file    App_Main.c
 * @brief   Application main: 44 KB @ 0x08004800, started by the bootloader.
 *          Cooperative scheduler (EcuM/Os replacement, project-specific):
 *            1 ms  : Can, CanTp
 *            10 ms : Dcm, Dem, IoHwAb, Com TX, Wdg
 *            100 ms: Sensor SWC + bus-off monitor (via RTE)
 *
 *  LED (PC13): off = OK, toggles every 2 s = a DTC is currently failed (testFailed).
 *  With TST_TARGET (TESTER=self): built-in self-test, see Test_Target/App_SelfTest.c
 */
#include "Std_Types.h"
#include "Ecu_Cfg.h"
#include "Flash_Layout.h"
#include "Stm32f103_Reg.h"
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
#include "Com.h"
#include "NvM.h"
#include "Dem.h"
#include "IoHwAb.h"
#include "Rte.h"
#include "Lib.h"
#if (ECU_NUM_BMP280 > 0u)
#include "Cdd_Bmp280.h"
#endif
#if (ECU_HAS_INA219 == 1u)
#include "Cdd_Ina219.h"
#endif
#if (TST_TARGET != 0)
#include "Tst_Uds.h"
#include "Tst_Led.h"
#include "Tst_TimeSrv.h"
#include "App_SelfTest.h"
#endif

int main(void)
{
    uint32 last1ms, last10ms, last100ms, lastLed;

    SCB->VTOR = APP_START_ADDR;       /* already set by the bootloader, kept for safety */

    /* ---- BSW init (EcuM) ---- */
    Mcu_Init();
    Wdg_Init();
    Port_Init(&Port_Config);
    Gpt_Init();
    Fls_Init();
    NvM_Init();                       /* Fee: may format the DTC area on first start */
    Dem_Init();
    Wdg_Trigger();
    if (CanIf_Init() != E_OK) {
        Dio_WriteChannel(DIO_CH_LED, STD_LOW);         /* LED on = CAN init failed */
        for (;;) { Wdg_Trigger(); }
    }
    CanTp_Init();
    Dcm_Init(DCM_DEFAULT_SESSION);
    Com_Init();
    IoHwAb_Init();
#if (ECU_NUM_BMP280 > 0u)
    Cdd_Bmp280_Init();
#endif
#if (ECU_HAS_INA219 == 1u)
    Cdd_Ina219_Init();
#endif
    Wdg_Trigger();

    /* ---- SWC ---- */
    Rte_Start();
#if (TST_TARGET != 0)
    Tst_Uds_Init();
    Tst_TimeSrv_Init();
    App_SelfTest_Init();
#endif

    last1ms = last10ms = last100ms = lastLed = Gpt_GetTickMs();
    for (;;) {
        uint32 now = Gpt_GetTickMs();
        if (now != last1ms) {
            last1ms = now;
            Can_MainFunction_Write();          /* TX confirmations first */
            Can_MainFunction_Read();
            CanTp_MainFunction();
#if (TST_TARGET != 0)
            Tst_Uds_MainFunction();
            Tst_TimeSrv_MainFunction();
            App_SelfTest_MainFunction();
#endif
        }
        if (Lib_Elapsed(now, last10ms) >= 10u) {
            last10ms = now;
            Dcm_MainFunction();
            Dem_MainFunction();
            IoHwAb_MainFunction();
            Rte_MainFunction_10ms();
            Com_MainFunctionTx();
            Wdg_Trigger();
        }
        if (Lib_Elapsed(now, last100ms) >= 100u) {
            last100ms = now;
            Rte_MainFunction_100ms();
        }
#if (TST_TARGET != 0)
        Tst_Led_Show(App_SelfTest_GetResult(), App_SelfTest_GetFailedStep(), now);
        (void)lastLed;
#else
        if (Dem_AnyTestFailed() == TRUE) {
            if (Lib_Elapsed(now, lastLed) >= 2000u) {
                lastLed = now;
                (void)Dio_FlipChannel(DIO_CH_LED);
            }
        } else {
            Dio_WriteChannel(DIO_CH_LED, STD_HIGH);    /* LED off */
            lastLed = now;
        }
#endif
    }
}
