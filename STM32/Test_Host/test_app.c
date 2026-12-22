/**
 * Host test (App image): the SAME self-test (Test_Target/App_SelfTest.c) as on the board,
 * against the SAME App stack (diag + Com + Dem/NvM/Fee + RTE + SWC + CDDs on simulated sensors).
 * The bootloader is simulated with the real Boot_Decide() / Boot_ReleaseToApp().
 */
#include <stdlib.h>
#include "sim_common.h"
#include "CanIf.h"
#include "CanTp.h"
#include "Dcm.h"
#include "Can.h"
#include "Fls.h"
#include "Com.h"
#include "NvM.h"
#include "Dem.h"
#include "IoHwAb.h"
#include "Rte.h"
#include "Tst_Uds.h"
#include "Tst_TimeSrv.h"
#include "App_SelfTest.h"
#include "Boot_Ctrl.h"
#if (ECU_NUM_BMP280 > 0u)
#include "Cdd_Bmp280.h"
#endif
#if (ECU_HAS_INA219 == 1u)
#include "Cdd_Ina219.h"
#endif

int t_pass, t_fail;
static int bootVisits;

static int boot_sim(void)                     /* returns 1 if the App is started */
{
    int guard;
    for (guard = 0; guard < 4; guard++) {
        Boot_DecisionType d = Boot_Decide();
        if (d == BOOT_DECISION_JUMP_APP) return 1;
        if (d == BOOT_DECISION_STAY_NO_APP) return 0;
        bootVisits++;
        sim_tick += 5000u;                     /* Programming session, S3 expires */
        if (Boot_ReleaseToApp() == FALSE) return 0;
    }
    return 0;
}

static void app_start(void)                    /* = App_Main.c init sequence */
{
    NvM_Init(); Dem_Init();
    CanIf_Init(); CanTp_Init(); Dcm_Init(DCM_DEFAULT_SESSION);
    Com_Init(); IoHwAb_Init();
#if (ECU_NUM_BMP280 > 0u)
    { int i; for (i = 0; i < 2; i++) sim_bmp[i].inSpiMode = 0; }   /* sensors keep power, MCU resets */
    Cdd_Bmp280_Init();
#endif
#if (ECU_HAS_INA219 == 1u)
    Cdd_Ina219_Init();
#endif
    Rte_Start();
    Tst_Uds_Init(); Tst_TimeSrv_Init(); App_SelfTest_Init();
}

static void sensors_ok(void)
{
    sim_bmp_setup(0, 1, 0x58); sim_bmp_setup(1, 1, 0x60);
    sim_ina_setup(1);
    sim_irLevel = 1;
    sim_busOff = 0;
}

/* returns failed step (0 = PASS, 255 = harness problem) */
static int run(const char *name, int randomBus, unsigned seed, const char *ota, int keepDtc)
{
    uint32 limit = 150000u;
    int ok;
    static uint8 dtcArea[DTC_SIZE];
    memcpy(dtcArea, &sim_flash[DTC_START_ADDR - SIM_FLASH_BASE], DTC_SIZE);
    sim_flash_erase_all(); sim_write_bootinfo(); sim_load(ota, APP_HEADER_START_ADDR);
    if (keepDtc) memcpy(&sim_flash[DTC_START_ADDR - SIM_FLASH_BASE], dtcArea, DTC_SIZE);
    Tst_Stage_Write(0);
    sim_tick = 0; sim_resetCount = 0; sim_resetPending = 0; bootVisits = 0; sim_txFrames = 0;
    sim_randomBus = randomBus; srand(seed);
    if (!boot_sim()) { printf("  %s: boot did not start the App\n", name); return 255; }
    app_start();
    while (App_SelfTest_GetResult() == TST_RUNNING && sim_tick < limit) {
        sim_tick++;
        sim_bus_ms();
        Can_MainFunction_Write();
        Can_MainFunction_Read();
        CanTp_MainFunction();
        Tst_Uds_MainFunction();
        Tst_TimeSrv_MainFunction();
        App_SelfTest_MainFunction();
        if (sim_tick % 10u == 0u) { Dcm_MainFunction(); Dem_MainFunction(); IoHwAb_MainFunction(); Rte_MainFunction_10ms(); Com_MainFunctionTx(); }
        if (sim_tick % 100u == 0u) { Rte_MainFunction_100ms(); }
        if (sim_resetPending) {
            sim_resetPending = 0;
            if (!boot_sim()) break;
            app_start();
        }
    }
    ok = (App_SelfTest_GetResult() == TST_PASSED) && sim_resetCount == 2 && bootVisits == 1 && !sim_flag_set();
    printf("  %-38s : %s", name, ok ? "PASS" : "FAIL");
    if (App_SelfTest_GetResult() == TST_FAILED) printf(" (step %u)", App_SelfTest_GetFailedStep());
    printf("  [%u ms, %u frames, %d resets, %d boot visit]\n", sim_tick, sim_txFrames, sim_resetCount, bootVisits);
    if (ok) return 0;
    return (App_SelfTest_GetResult() == TST_FAILED) ? App_SelfTest_GetFailedStep() : 255;
}

int main(int argc, char **argv)
{
    int i;
    char nm[64];
    (void)argc;
    printf("== APP SELF-TEST (host) ECU%d ==\n", ECU_ID);
    sim_flash_erase_all();
    sensors_ok();
    CHECK(run("ideal bus, all sensors", 0, 0, argv[1], 0) == 0, "self-test all steps (diag, boot, sensors, CAN, DTC)");
    sensors_ok();
    CHECK(run("again, DTC memory kept from last run", 0, 0, argv[1], 1) == 0, "self-test repeatable (DTC area not virgin)");
    for (i = 1; i <= 6; i++) {
        snprintf(nm, sizeof nm, "random bus, seed %d", i);
        sensors_ok();
        CHECK(run(nm, 1, (unsigned)i, argv[1], 1) == 0, "self-test on random bus");
    }
    printf("-- missing sensor must be reported by the LED step number\n");
#if (ECU_NUM_BMP280 > 0u)
    sensors_ok(); sim_bmp_setup(0, 0, 0x58);
    CHECK(run("BMP280 #1 missing", 0, 0, argv[1], 0) == 19, "BMP280 #1 missing -> step 19");
    sensors_ok(); sim_bmp_setup(1, 0, 0x58);
    CHECK(run("BMP280 #2 missing", 0, 0, argv[1], 0) == 20, "BMP280 #2 missing -> step 20");
    sensors_ok(); sim_irLevel = 0;
    CHECK(run("IR obstacle in front", 0, 0, argv[1], 0) == 0, "IR obstacle -> still PASS (IR value 0 or 1)");
#endif
#if (ECU_HAS_INA219 == 1u)
    sensors_ok(); sim_inaPresent = 0;
    CHECK(run("INA219 missing", 0, 0, argv[1], 0) == 19, "INA219 missing -> step 19");
    sensors_ok(); sim_inaReg[2] = (uint16)((2000 / 4) << 3);
    CHECK(run("INA219 bus 2.0 V (under-voltage DTC)", 0, 0, argv[1], 0) == 0, "real sensor DTC present -> phase 5 steps still PASS");
#endif
    printf("APP ECU%d: %d passed, %d failed\n", ECU_ID, t_pass, t_fail);
    return t_fail ? 1 : 0;
}
