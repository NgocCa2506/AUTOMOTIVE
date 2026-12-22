#include "Swc_PowerManager.h"
#include "Rte.h"
#include "SchM.h"
#include <Arduino.h>

static boolean              pm_offPending = FALSE;
static Rte_VehicleStateType pm_vehicle = RTE_VEHICLE_STOPPED;

void Swc_PowerManager_Init(void)
{
    pm_offPending = FALSE;
    pm_vehicle = RTE_VEHICLE_STOPPED;
}

void Swc_PowerManager_SetEcuPower(boolean on)
{
    Rte_OtaStateType ota;
    (void)Rte_Read_OtaManager_State(&ota);
    if ((on == FALSE) && ((ota.busy == TRUE) || (Rte_Read_UpdateManager_Busy() == TRUE))) {
        SchM_Enter(SCHM_EA_SWC); pm_offPending = TRUE; SchM_Exit(SCHM_EA_SWC);
        Serial.println("[PowerManager] ECU power OFF requested during OTA -> deferred");
        return;
    }
    SchM_Enter(SCHM_EA_SWC); pm_offPending = FALSE; SchM_Exit(SCHM_EA_SWC);
    Rte_Call_IoHwAb_SetEcuPower(on);
    Serial.printf("[PowerManager] ECU power %s\n", on ? "ON" : "OFF");
}

void Swc_PowerManager_SetVehicleState(Rte_VehicleStateType s)
{
    SchM_Enter(SCHM_EA_SWC); pm_vehicle = s; SchM_Exit(SCHM_EA_SWC);
    Serial.printf("[PowerManager] vehicle %s\n", s == RTE_VEHICLE_RUNNING ? "RUNNING" : "STOPPED");
}

void Swc_PowerManager_OtaFinished(void)
{
    boolean off;
    SchM_Enter(SCHM_EA_SWC); off = pm_offPending; pm_offPending = FALSE; SchM_Exit(SCHM_EA_SWC);
    if (off == TRUE) {
        Rte_Call_IoHwAb_SetEcuPower(FALSE);
        Serial.println("[PowerManager] deferred ECU power OFF applied");
    }
}

void Swc_PowerManager_GetState(Rte_PowerStateType *s)
{
    s->ecuPower = Rte_Call_IoHwAb_GetEcuPower();
    SchM_Enter(SCHM_EA_SWC);
    s->powerOffPending = pm_offPending;
    s->vehicleState = pm_vehicle;
    SchM_Exit(SCHM_EA_SWC);
}
