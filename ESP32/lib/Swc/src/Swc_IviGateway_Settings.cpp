/**
 * @file    Swc_IviGateway_Settings.cpp
 * @brief   Settings of the Qt app (phase 7): the ESP32 is the master copy.
 *          Qt sends the WHOLE settings object ({"cmd":"setSettings","data":{...}}); it is kept in
 *          RAM at once (effective immediately for every reader) and written to NVS
 *          GW_SETTINGS_SAVE_DELAY_MS after the last change (slider drags = 1 write).
 */
#include "Swc_IviGateway_Internal.h"
#include "Gw_Cfg.h"
#include "SchM.h"
#include <string.h>

namespace {
char   set_json[GW_SETTINGS_MAX_LEN + 1u];
bool   set_dirty;
uint32 set_changedAt;
}

void IviSettings_Init(void)
{
    uint16 n = Rte_Call_SettingsStore_Load(set_json, sizeof(set_json));
    if (n == 0u || set_json[0] != '{') { set_json[0] = 0; }
    set_dirty = false;
}

const char *IviSettings_Get(void) { return set_json; }

bool IviSettings_Set(const char *json)
{
    size_t n = strlen(json);
    if (n == 0u || n > GW_SETTINGS_MAX_LEN) { return false; }
    SchM_Enter(SCHM_EA_SWC);
    memcpy(set_json, json, n + 1u);
    set_dirty = true;
    set_changedAt = Rte_Read_Bsw_TimeMs();
    SchM_Exit(SCHM_EA_SWC);
    return true;
}

void IviSettings_MainFunction(void)
{
    if (!set_dirty || (uint32)(Rte_Read_Bsw_TimeMs() - set_changedAt) < GW_SETTINGS_SAVE_DELAY_MS) { return; }
    set_dirty = false;
    if (Rte_Call_SettingsStore_Save(set_json) != E_OK) {
        set_dirty = true;                                  /* retry later */
        set_changedAt = Rte_Read_Bsw_TimeMs();
    }
}
