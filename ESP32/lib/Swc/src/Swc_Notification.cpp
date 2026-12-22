#include "Swc_Notification.h"
#include "Rte.h"
#include "Gw_Cfg.h"
#include <string.h>
#include "SchM.h"
#include <stdio.h>

namespace {
Notif::Store nt_store;

struct EcuTrack {
    bool   seenOnline;      /* online at least once since start / power on */
    bool   online;
    uint8  dtcConfirmed, dtcActive, faults;
    bool   readPending;
    uint32 readAt;          /* time of the scheduled DTC read            */
    uint32 lastRead;
    uint32 offlineSince;
    bool   lostReported;
};
EcuTrack nt_ecu[GW_NUM_ECUS];

bool   nt_battLowTiming;
uint32 nt_battLowSince;
bool   nt_otaBusy;
uint32 nt_savedRevision;
uint32 nt_changedAt;
uint32 nt_lastRun;
bool   nt_started;
bool   nt_inRead;            /* re-entrancy guard (DTC read is blocking) */

uint32 nowUnix()
{
    Rte_SystemStatusType s;
    (void)Rte_Read_Bsw_SystemStatus(&s);
    return (s.timeSynced == TRUE) ? s.unixTime : Notif::NOTIF_TS_NONE;
}

/* tire position of a DTC (Gw_Cfg.h mapping), NOTIF_POS_NONE if not a tire DTC */
uint8 tirePos(uint8 ecu, uint32 dtc)
{
    uint8 idx;
    if (dtc == 0x911013u || dtc == 0x914116u)      { idx = 0u; }
    else if (dtc == 0x912013u || dtc == 0x914216u) { idx = 1u; }
    else { return Notif::NOTIF_POS_NONE; }
    if (ecu == GW_TIRE_FL_ECU && idx == GW_TIRE_FL_IDX) { return 0u; }
    if (ecu == GW_TIRE_FR_ECU && idx == GW_TIRE_FR_IDX) { return 1u; }
    if (ecu == GW_TIRE_RL_ECU && idx == GW_TIRE_RL_IDX) { return 2u; }
    if (ecu == GW_TIRE_RR_ECU && idx == GW_TIRE_RR_IDX) { return 3u; }
    return Notif::NOTIF_POS_NONE;
}

void readDtcs(uint8 ecu, EcuTrack &t, uint32 now)
{
    Rte_DtcType e[DiagTester::MAX_DTC];
    nt_inRead = true;
    sint32 n = Rte_Call_DiagManager_ReadDtcs(ecu, e, DiagTester::MAX_DTC);
    nt_inRead = false;
    t.lastRead = now;
    if (n < 0) {                                   /* busy (OTA) or no answer: retry later */
        t.readPending = true;
        t.readAt = now + GW_NOTIF_DTC_RETRY_MS;
        return;
    }
    Notif::DtcInfo list[DiagTester::MAX_DTC];
    for (sint32 i = 0; i < n; ++i) {
        Notif::DtcInfo &d = list[i];
        memset(&d, 0, sizeof(d));
        d.dtc = e[i].dtc;
        d.status = e[i].status;
        d.occurrence = e[i].occurrence;
        d.firstTs = e[i].firstTs;
        d.lastTs = e[i].lastTs;
        d.ffValid = e[i].ffValid;
        memcpy(d.ff, e[i].ff, Notif::NOTIF_FF_SIZE);
        d.pos = tirePos(ecu, d.dtc);
    }
    (void)nt_store.syncEcuDtcs(ecu, list, (uint8)n, nowUnix());
}

/* phase 9: events from other tasks (Swc_UpdateManager), applied in the loop task */
struct NtEvent {
    uint8 type;                 /* 1 update offer, 2 remove offer, 3 OTA result */
    uint8 ecu, a, b;
    uint8 ver[3], running[3];
    char  msg[48];
};
const uint8 NT_Q_SIZE = 8u;
NtEvent nt_q[NT_Q_SIZE];          /* ring buffer, SchM_EA_SWC protected (writer: other tasks) */
uint8   nt_qHead, nt_qCount;

bool popEvent(NtEvent &ev)
{
    bool ok = false;
    SchM_Enter(SCHM_EA_SWC);
    if (nt_qCount > 0u) {
        ev = nt_q[nt_qHead];
        nt_qHead = uint8((nt_qHead + 1u) % NT_Q_SIZE);
        --nt_qCount;
        ok = true;
    }
    SchM_Exit(SCHM_EA_SWC);
    return ok;
}

void drainEvents()
{
    NtEvent ev;
    while (popEvent(ev)) {
        if (ev.type == 1)      (void)nt_store.setUpdate(ev.ecu, ev.ver, ev.running, ev.a, ev.b, ev.msg, nowUnix());
        else if (ev.type == 2) (void)nt_store.removeUpdate(ev.ecu);
        else if (ev.type == 3) (void)nt_store.addOtaResult(ev.ecu, ev.a, ev.ver, ev.msg, nowUnix());
    }
}

void post(const NtEvent &ev)
{
    SchM_Enter(SCHM_EA_SWC);
    if (nt_qCount < NT_Q_SIZE) {                    /* full: event dropped (8 pending is far more than needed) */
        nt_q[(nt_qHead + nt_qCount) % NT_Q_SIZE] = ev;
        ++nt_qCount;
    }
    SchM_Exit(SCHM_EA_SWC);
}

void schedule(EcuTrack &t, uint32 now)
{
    if (!t.readPending) { t.readPending = true; t.readAt = now + GW_NOTIF_DTC_READ_DELAY_MS; }
}
} // namespace

void Swc_Notification_Init(void)
{
    static uint8 blob[Notif::NOTIF_BLOB_SIZE];
    nt_store.clear();
    uint16 n = Rte_Call_NotifStore_Load(blob, sizeof(blob));
    if (n > 0u) { (void)nt_store.deserialize(blob, n); }
    memset(nt_ecu, 0, sizeof(nt_ecu));
    nt_battLowTiming = false;
    nt_otaBusy = false;
    nt_savedRevision = nt_store.revision();
    nt_started = false;
    nt_inRead = false;
}

void Swc_Notification_PostUpdate(uint8 ecu, const uint8 ver[3], const uint8 running[3], uint8 decision, uint8 dl, const char *msg)
{
    NtEvent ev; memset(&ev, 0, sizeof(ev));
    ev.type = 1; ev.ecu = ecu; ev.a = decision; ev.b = dl;
    memcpy(ev.ver, ver, 3); memcpy(ev.running, running, 3);
    if (msg) { strncpy(ev.msg, msg, sizeof(ev.msg) - 1u); }
    post(ev);
}

void Swc_Notification_PostRemoveUpdate(uint8 ecu)
{
    NtEvent ev; memset(&ev, 0, sizeof(ev));
    ev.type = 2; ev.ecu = ecu;
    post(ev);
}

void Swc_Notification_PostOtaResult(uint8 ecu, uint8 code, const uint8 ver[3], const char *msg)
{
    NtEvent ev; memset(&ev, 0, sizeof(ev));
    ev.type = 3; ev.ecu = ecu; ev.a = code;
    memcpy(ev.ver, ver, 3);
    if (msg) { strncpy(ev.msg, msg, sizeof(ev.msg) - 1u); }
    post(ev);
}

void Swc_Notification_MainFunction(void)
{
    if (nt_inRead) { return; }
    drainEvents();
    uint32 now = Rte_Read_Bsw_TimeMs();
    if (nt_started && (uint32)(now - nt_lastRun) < 100u) { return; }
    nt_started = true;
    nt_lastRun = now;

    Rte_PowerStateType pwr;
    Rte_OtaStateType ota;
    (void)Rte_Read_PowerManager_State(&pwr);
    (void)Rte_Read_OtaManager_State(&ota);

    /* ---- OTA finished ---- */
    if (nt_otaBusy && (ota.busy == FALSE)) {
        uint8 ver[3] = { 0u, 0u, 0u };
        unsigned a = 0, b = 0, c = 0;
        if (sscanf(ota.version, "%u.%u.%u", &a, &b, &c) == 3) { ver[0] = (uint8)a; ver[1] = (uint8)b; ver[2] = (uint8)c; }
        (void)nt_store.addOta(ota.ecu, ota.success == TRUE, ver, ota.message, nowUnix());
    }
    nt_otaBusy = (ota.busy == TRUE);

    /* ---- ECUs: DTC changes, lost / back ---- */
    for (uint8 ecu = 1u; ecu <= GW_NUM_ECUS; ++ecu) {
        EcuTrack &t = nt_ecu[ecu - 1u];
        Rte_EcuStatusType st;
        (void)Rte_Read_Com_EcuStatus(ecu, &st);
        const bool online = (st.online == TRUE);
        if (online) {
            if (!t.online || st.dtcConfirmed != t.dtcConfirmed || (uint8)st.dtcActive != t.dtcActive || st.faults != t.faults) {
                schedule(t, now);
            } else if (st.dtcActive == TRUE && (uint32)(now - t.lastRead) >= GW_NOTIF_DTC_REFRESH_MS) {
                schedule(t, now);
            }
            if (t.lostReported) { (void)nt_store.ecuBack(ecu); t.lostReported = false; }
            t.seenOnline = true;
            t.dtcConfirmed = st.dtcConfirmed;
            t.dtcActive = (uint8)st.dtcActive;
            t.faults = st.faults;
        } else {
            if (t.online) { t.offlineSince = now; }
            const bool expected = (pwr.ecuPower == FALSE) || (pwr.powerOffPending == TRUE) ||
                                  (ota.busy == TRUE && (ota.ecu == ecu || ota.ecu == 0u));
            if (expected) {
                t.offlineSince = now;                       /* restart the timer after the expected phase */
                if (pwr.ecuPower == FALSE) { t.seenOnline = false; }
            } else if (t.seenOnline && !t.lostReported && (uint32)(now - t.offlineSince) >= GW_NOTIF_ECU_LOST_MS) {
                (void)nt_store.ecuLost(ecu, nowUnix());
                t.lostReported = true;
            }
            t.readPending = false;
        }
        t.online = online;
        if (online && t.readPending && (sint32)(now - t.readAt) >= 0) {
            t.readPending = false;
            readDtcs(ecu, t, now);
        }
    }

    /* ---- battery ---- */
    Rte_VehicleDataType v;
    (void)Rte_Read_VehicleData_State(&v);
    if (v.battery.valid == TRUE && v.battery.charging == FALSE && v.battery.percent < GW_NOTIF_BATT_LOW_PERCENT) {
        if (!nt_battLowTiming) { nt_battLowTiming = true; nt_battLowSince = now; }
        if ((uint32)(now - nt_battLowSince) >= GW_NOTIF_BATT_LOW_CONFIRM_MS) { (void)nt_store.batteryLow(v.battery.percent, nowUnix()); }
    } else {
        nt_battLowTiming = false;
        if (v.battery.valid == TRUE && (v.battery.charging == TRUE || v.battery.percent >= GW_NOTIF_BATT_OK_PERCENT)) {
            (void)nt_store.batteryOk();
        }
    }

    /* ---- persistence (debounced) ---- */
    if (nt_store.revision() != nt_savedRevision) {
        static uint32 lastRev = 0u;
        if (nt_store.revision() != lastRev) { lastRev = nt_store.revision(); nt_changedAt = now; }
        if ((uint32)(now - nt_changedAt) >= GW_NOTIF_SAVE_DELAY_MS) {
            static uint8 blob[Notif::NOTIF_BLOB_SIZE];
            size_t n = nt_store.serialize(blob, sizeof(blob));
            if (n > 0u && Rte_Call_NotifStore_Save(blob, (uint16)n) == E_OK) { nt_savedRevision = nt_store.revision(); }
            else { nt_changedAt = now; }
        }
    }
}

const Notif::Store &Swc_Notification_GetStore(void) { return nt_store; }
boolean Swc_Notification_MarkRead(uint16 id)        { return nt_store.markRead(id) ? TRUE : FALSE; }
boolean Swc_Notification_MarkAllRead(void)          { return nt_store.markAllRead() ? TRUE : FALSE; }
boolean Swc_Notification_Remove(uint16 id)          { return nt_store.remove(id) ? TRUE : FALSE; }

void Swc_Notification_DtcCleared(uint8 ecu)
{
    (void)nt_store.removeDtcsOfEcu(ecu);
    if (ecu >= 1u && ecu <= GW_NUM_ECUS) { schedule(nt_ecu[ecu - 1u], Rte_Read_Bsw_TimeMs()); }   /* confirm */
}
