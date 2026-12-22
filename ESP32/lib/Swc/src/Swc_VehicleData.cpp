#include "Swc_VehicleData.h"
#include "Rte.h"
#include "SchM.h"
#include "Gw_Cfg.h"
#include "VehicleData_Logic.h"
#include <string.h>

namespace {
const VehicleData::BatteryConfig vd_battCfg = { GW_BATT_CELLS, GW_BATT_CHARGE_MA, GW_BATT_CHARGE_CONFIRM_MS,
                                                GW_BATT_CHARGE_RELEASE_MS };
VehicleData::BatteryMonitor vd_batt(vd_battCfg);
Rte_VehicleDataType vd_state;
uint32 vd_lastSample;
bool   vd_started;

struct TireMap { uint8 ecu; uint8 idx; };
const TireMap vd_tireMap[RTE_NUM_TIRES] = {
    { GW_TIRE_FL_ECU, GW_TIRE_FL_IDX }, { GW_TIRE_FR_ECU, GW_TIRE_FR_IDX },
    { GW_TIRE_RL_ECU, GW_TIRE_RL_IDX }, { GW_TIRE_RR_ECU, GW_TIRE_RR_IDX },
};

boolean irOf(uint8 ecu)
{
    Rte_EcuStatusType st;
    (void)Rte_Read_Com_EcuStatus(ecu, &st);
    return ((st.online == TRUE) && (st.ir == 1u)) ? TRUE : FALSE;
}
} // namespace

void Swc_VehicleData_Init(void)
{
    vd_batt.reset();
    memset(&vd_state, 0, sizeof(vd_state));
    vd_started = false;
}

void Swc_VehicleData_MainFunction(void)
{
    uint32 now = Rte_Read_Bsw_TimeMs();
    if (vd_started && (uint32)(now - vd_lastSample) < GW_BATT_SAMPLE_MS) { return; }
    vd_started = true;
    vd_lastSample = now;

    Rte_VehicleDataType n;
    memset(&n, 0, sizeof(n));

    /* ---- battery (ECU2 INA219) ---- */
    Rte_EcuStatusType st2;
    Rte_PwrSensorType p;
    (void)Rte_Read_Com_EcuStatus(2u, &st2);
    (void)Rte_Read_Com_PwrSensor(2u, &p);
    vd_batt.update(now, (st2.online == TRUE) && (p.valid == TRUE), p.busMv, p.currentMa);
    const VehicleData::BatteryState &b = vd_batt.state();
    n.battery.valid = b.valid ? TRUE : FALSE;
    n.battery.percent = b.percent;
    n.battery.mv = b.mv;
    n.battery.ma = b.ma;
    n.battery.charging = b.charging ? TRUE : FALSE;

    /* ---- tires ---- */
    for (uint8 t = 0u; t < RTE_NUM_TIRES; ++t) {
        Rte_EcuStatusType st;
        Rte_EnvSensorType e;
        Rte_TireType &o = n.tire[t];
        o.ecu = vd_tireMap[t].ecu;
        o.idx = vd_tireMap[t].idx;
        (void)Rte_Read_Com_EcuStatus(o.ecu, &st);
        (void)Rte_Read_Com_EnvSensor(o.ecu, o.idx, &e);
        o.online   = st.online;
        o.valid    = ((st.online == TRUE) && (e.valid == TRUE)) ? TRUE : FALSE;
        o.fault    = ((st.online == TRUE) && ((st.faults & (uint8)(1u << o.idx)) != 0u)) ? TRUE : FALSE;
        o.lowPressure = ((st.online == TRUE) && ((st.faults & (uint8)(4u << o.idx)) != 0u)) ? TRUE : FALSE;
        o.pressPa  = e.pressPa;
        o.tempC100 = e.tempC100;
    }

    /* ---- mirrors ---- */
    n.mirrorLeft  = irOf(GW_MIRROR_LEFT_ECU);
    n.mirrorRight = irOf(GW_MIRROR_RIGHT_ECU);

    SchM_Enter(SCHM_EA_SWC);
    vd_state = n;
    SchM_Exit(SCHM_EA_SWC);
}

void Swc_VehicleData_GetState(Rte_VehicleDataType *s)
{
    SchM_Enter(SCHM_EA_SWC);
    *s = vd_state;
    SchM_Exit(SCHM_EA_SWC);
}
