/**
 * @file    Swc_Sensor.c
 * @brief   100 ms: read sensors (re-init missing ones every 1 s), report to Dem,
 *          publish to Com, ECU status frame (IR, faults, version, alive).
 *
 *  Dem reports (debounced 3 x 100 ms in Dem):
 *   MCU1/3: BMP #1 / #2 comm (valid?), over-temperature (max of valid sensors,
 *           > 40.00 C fail, < 38.00 C pass, hysteresis in between = no report),
 *           low tire pressure per sensor (< 95.0 kPa fail, > 97.0 kPa pass, phase 8)
 *   Status frame byte 6: bit0/1 sensor #1/#2 invalid, bit2/3 low pressure DTC #1/#2 testFailed
 *   MCU2  : INA219 comm, over-current (|I| > 500 / < 450 mA), under-voltage (< 9.6 / > 9.9 V, 3S)
 *   Thresholds: Config/Ecu_Cfg.h
 */
#include "Swc_Sensor.h"
#include "Rte.h"
#include "Dem_Cfg.h"
#include "Lib.h"

static uint8 swc_alive;
static uint8 swc_reinitCnt;
static uint8 swc_faults;
static uint8 swc_ver[3];

#if (ECU_NUM_BMP280 > 0u)
static Swc_Sensor_EnvType swc_env[ECU_NUM_BMP280];
#endif
#if (ECU_HAS_INA219 == 1u)
static Swc_Sensor_PwrType swc_pwr;
#endif

static void Swc_Report(Dem_EventIdType ev, boolean failed)
{
    (void)Rte_Call_Dem_SetEventStatus(ev, (failed == TRUE) ? DEM_EVENT_STATUS_PREFAILED : DEM_EVENT_STATUS_PREPASSED);
}

void Swc_Sensor_Init(void)
{
    swc_alive = 0u;
    swc_reinitCnt = 0u;
    swc_faults = 0u;
    (void)Rte_Read_AppVersion(swc_ver);
#if (ECU_NUM_BMP280 > 0u)
    Lib_MemSet(swc_env, 0u, sizeof(swc_env));
#endif
#if (ECU_HAS_INA219 == 1u)
    Lib_MemSet(&swc_pwr, 0u, sizeof(swc_pwr));
#endif
}

void Swc_Sensor_MainFunction_100ms(void)
{
    boolean reinit;
    uint8 ir = 0xFFu;

    swc_alive++;
    swc_reinitCnt++;
    reinit = (swc_reinitCnt >= SWC_REINIT_CYCLES) ? TRUE : FALSE;
    if (reinit == TRUE) { swc_reinitCnt = 0u; }
    swc_faults = 0u;

#if (ECU_NUM_BMP280 > 0u)
    {
        uint8 i;
        sint32 maxT = -100000;
        boolean anyValid = FALSE;
        for (i = 0u; i < ECU_NUM_BMP280; i++) {
            Swc_Sensor_EnvType *e = &swc_env[i];
            if ((Rte_Call_Env_IsReady(i) == FALSE) && (reinit == TRUE)) {
                (void)Rte_Call_Env_InitSensor(i);
            }
            e->valid = (Rte_Call_Env_ReadSensor(i, &e->tempC100, &e->pressPa) == E_OK) ? 1u : 0u;
            if (e->valid == 0u) {
                swc_faults |= (uint8)(SWC_FAULT_SENSOR1 << i);
            } else {
                anyValid = TRUE;
                if (e->tempC100 > maxT) { maxT = e->tempC100; }
                /* low tire pressure (only with a valid reading) */
                Dem_EventIdType lp = (i == 0u) ? DEM_EVT_LOWPRESS1 : DEM_EVT_LOWPRESS2;
                if (e->pressPa < APP_LOWPRESS_SET_PA)      { Swc_Report(lp, TRUE); }
                else if (e->pressPa > APP_LOWPRESS_CLR_PA) { Swc_Report(lp, FALSE); }
                else { /* hysteresis band */ }
            }
            (void)Rte_Write_EnvData(i, e->tempC100, e->pressPa, e->valid, swc_alive);
        }
        Swc_Report(DEM_EVT_BMP1_COMM, (swc_env[0].valid == 0u) ? TRUE : FALSE);
        Swc_Report(DEM_EVT_BMP2_COMM, (swc_env[1].valid == 0u) ? TRUE : FALSE);
        if (anyValid == TRUE) {
            if (maxT > APP_OVERTEMP_SET_C100)      { Swc_Report(DEM_EVT_OVERTEMP, TRUE); }
            else if (maxT < APP_OVERTEMP_CLR_C100) { Swc_Report(DEM_EVT_OVERTEMP, FALSE); }
            else { /* hysteresis band: no report */ }
        }
        if (Rte_Call_Dem_GetEventFailed(DEM_EVT_LOWPRESS1) == TRUE) { swc_faults |= SWC_FAULT_LOWPRESS1; }
        if (Rte_Call_Dem_GetEventFailed(DEM_EVT_LOWPRESS2) == TRUE) { swc_faults |= SWC_FAULT_LOWPRESS2; }
    }
#endif

#if (ECU_HAS_INA219 == 1u)
    if ((Rte_Call_Pwr_IsReady() == FALSE) && (reinit == TRUE)) {
        (void)Rte_Call_Pwr_InitSensor();
    }
    swc_pwr.valid = (Rte_Call_Pwr_ReadSensor(&swc_pwr.busMv, &swc_pwr.currentMa, &swc_pwr.powerMw) == E_OK) ? 1u : 0u;
    if (swc_pwr.valid == 0u) { swc_faults |= SWC_FAULT_SENSOR1; }
    Swc_Report(DEM_EVT_INA_COMM, (swc_pwr.valid == 0u) ? TRUE : FALSE);
    if (swc_pwr.valid == 1u) {
        sint32 absI = (swc_pwr.currentMa < 0) ? -(sint32)swc_pwr.currentMa : (sint32)swc_pwr.currentMa;
        if (absI > APP_OVERCURRENT_SET_MA)      { Swc_Report(DEM_EVT_OVERCURRENT, TRUE); }
        else if (absI < APP_OVERCURRENT_CLR_MA) { Swc_Report(DEM_EVT_OVERCURRENT, FALSE); }
        else { }
  #if (APP_UNDERVOLT_ENABLE == 1u)
        if (swc_pwr.busMv < APP_UNDERVOLT_SET_MV)      { Swc_Report(DEM_EVT_UNDERVOLTAGE, TRUE); }
        else if (swc_pwr.busMv > APP_UNDERVOLT_CLR_MV) { Swc_Report(DEM_EVT_UNDERVOLTAGE, FALSE); }
        else { }
  #endif
    }
    (void)Rte_Write_PwrData(swc_pwr.busMv, swc_pwr.currentMa, swc_pwr.powerMw, swc_pwr.valid, swc_alive);
#endif

    (void)Rte_Read_IrState(&ir);
    (void)Rte_Write_EcuStatus(ir, swc_faults, swc_ver, swc_alive);
}

void Swc_Sensor_GetEnv(uint8 idx, Swc_Sensor_EnvType *e)
{
#if (ECU_NUM_BMP280 > 0u)
    if (idx < ECU_NUM_BMP280) { *e = swc_env[idx]; return; }
#endif
    (void)idx;
    Lib_MemSet(e, 0u, sizeof(*e));
}

void Swc_Sensor_GetPwr(Swc_Sensor_PwrType *p)
{
#if (ECU_HAS_INA219 == 1u)
    *p = swc_pwr;
#else
    Lib_MemSet(p, 0u, sizeof(*p));
#endif
}

uint8 Swc_Sensor_GetFaults(void) { return swc_faults; }
