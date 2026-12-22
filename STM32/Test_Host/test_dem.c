/**
 * Host test of phase 5: Fee / MemIf / NvM / Dem / Dcm 0x19 0x14 / time request over CAN.
 * The Tst_TimeSrv plays the ESP32 time source, Tst_Uds the diagnostic tester.
 */
#include "sim_common.h"
#include "CanIf.h"
#include "Can.h"
#include "CanTp.h"
#include "Dcm.h"
#include "Com.h"
#include "NvM.h"
#include "Fee.h"
#include "Dem.h"
#include "Dem_Cfg.h"
#include "Rte.h"
#include "Lib.h"
#include "Fls.h"
#include "Tst_Uds.h"
#include "Tst_TimeSrv.h"

int t_pass, t_fail;
static uint8 res[300];
static const Dem_EventIdType EV0 = 0u;              /* first sensor event */
static const Dem_EventIdType EVB = DEM_EVT_CAN_BUSOFF;

static void step(void)
{
    sim_tick++;
    sim_bus_ms();
    Can_MainFunction_Write();
    Can_MainFunction_Read();
    CanTp_MainFunction();
    Tst_Uds_MainFunction();
    Tst_TimeSrv_MainFunction();
    if (sim_tick % 10u == 0u) { Dcm_MainFunction(); Dem_MainFunction(); Com_MainFunctionTx(); }
}
static void run(int ms) { while (ms-- > 0) step(); }

static void power_on(void)       /* EcuM init order of App_Main.c */
{
    NvM_Init(); Dem_Init();
    CanIf_Init(); CanTp_Init(); Dcm_Init(DCM_DEFAULT_SESSION); Com_Init();
    Tst_Uds_Init();
}

static int uds(const uint8 *req, int len)
{
    uint16 n; const uint8 *r;
    Tst_Uds_Request(req, (uint16)len, FALSE, 300);
    while (Tst_Uds_GetStatus() == TST_UDS_BUSY) step();
    if (Tst_Uds_GetStatus() != TST_UDS_DONE) return 0;
    r = Tst_Uds_GetResponse(&n); memcpy(res, r, n);
    return n;
}
#define UDS(...) ({ const uint8 q_[] = { __VA_ARGS__ }; uds(q_, sizeof q_); })

static void fail(Dem_EventIdType e) { int i; for (i = 0; i < 3; i++) Dem_SetEventStatus(e, DEM_EVENT_STATUS_PREFAILED); }
static void pass(Dem_EventIdType e) { int i; for (i = 0; i < 3; i++) Dem_SetEventStatus(e, DEM_EVENT_STATUS_PREPASSED); }
static Dem_EventRecordType rec(Dem_EventIdType e) { uint32 d; Dem_EventRecordType r; Dem_GetEventRecord(e, &d, &r); return r; }
static int nv(Dem_EventIdType e, Dem_EventRecordType *r) { return Fee_Read(NvM_BlockCfg[e].feeBlockNumber, (uint8 *)r) == E_OK; }

int main(void)
{
    Dem_EventRecordType r;
    uint32 dtc0;
    int n, i;

    printf("== PHASE 5 DTC TEST (host) ECU%d ==\n", ECU_ID);
    sim_flash_erase_all(); sim_tick = 1000; sim_bus_clear_log();
    Tst_TimeSrv_Init();
    power_on();
    dtc0 = Dem_EventCfg[EV0].dtc;
    CHECK(Fee_GetActivePage() == 0 && Fee_GetSequence() == 1 && Fee_GetUsedSlots() == 0, "virgin DTC area formatted (page 0, seq 1)");
    CHECK(Dem_GetConfirmedCount() == 0 && !Dem_AnyTestFailed(), "no DTC after first start");

    printf("-- 1. first failure, ESP32 answers\n");
    Dem_SetEventStatus(EV0, DEM_EVENT_STATUS_PREFAILED); Dem_SetEventStatus(EV0, DEM_EVENT_STATUS_PREFAILED);
    CHECK((rec(EV0).status & DEM_UDS_STATUS_TF) == 0, "2 x PREFAILED -> not failed yet (debounce)");
    Dem_SetEventStatus(EV0, DEM_EVENT_STATUS_PREFAILED);
    CHECK(Dem_IsWaitingForTime() && !nv(EV0, &r), "3rd PREFAILED -> FAILED, waiting for time, nothing in flash yet");
    run(30);
    CHECK(sim_bus_rx_count(CANID_TIME_REQ(ECU_ID)) == 1 && sim_bus_last(CANID_TIME_REQ(ECU_ID))[0] == 0x01,
          "time request 0x6F0+n [01] sent once");
    CHECK(nv(EV0, &r) && r.occurrence == 1 && r.firstTs == 0x66000000u && r.lastTs == 0x66000000u && r.ffValid == 1 &&
          r.status == 0x2F, "stored ONCE: occ 1, first = last = time from ESP32, freeze frame, status 0x2F");
    CHECK(Fee_GetUsedSlots() == 1, "exactly 1 flash record written");
    CHECK(Dem_AnyTestFailed() && Dem_GetConfirmedCount() == 1, "testFailed + confirmed count 1 (LED 4 Hz, status frame)");

    printf("-- 2. second failure, ESP32 does not answer / not synchronised\n");
    pass(EV0);
    CHECK((rec(EV0).status & DEM_UDS_STATUS_TF) == 0 && (rec(EV0).status & DEM_UDS_STATUS_CDTC), "3 x PREPASSED -> TF cleared, CDTC kept");
    Tst_TimeSrv_Configure(FALSE, 0, 0);
    fail(EV0); run(50);
    CHECK(nv(EV0, &r) && r.occurrence == 1, "after 50 ms: still waiting (flash unchanged)");
    run(80);
    CHECK(nv(EV0, &r) && r.occurrence == 2 && r.firstTs == 0x66000000u && r.lastTs == 0xFFFFFFFFu,
          "after 100 ms: occ 2, first kept, last = FFFFFFFF (unknown)");
    pass(EV0);
    Tst_TimeSrv_Configure(TRUE, 0x67000000u, 0);
    fail(EV0); run(30);
    CHECK(nv(EV0, &r) && r.occurrence == 3 && r.lastTs == 0xFFFFFFFFu, "ESP32 answers 'not synchronised' -> FFFFFFFF");
    Tst_TimeSrv_Configure(TRUE, 0x68000000u, 1);
    fail(EV0); run(200);
    CHECK(nv(EV0, &r) && r.occurrence == 3, "still failed -> no new occurrence, no flash write");

    printf("-- 3. two events fail together -> one time request, both stored\n");
    pass(EV0); n = sim_bus_rx_count(CANID_TIME_REQ(ECU_ID));
    fail(EV0); fail(EVB); run(30);
    CHECK(sim_bus_rx_count(CANID_TIME_REQ(ECU_ID)) == n + 1, "one time request for 2 events");
    CHECK(nv(EV0, &r) && r.occurrence == 4 && r.lastTs == 0x68000000u, "event 0 stored with time");
    CHECK(nv(EVB, &r) && r.occurrence == 1 && r.firstTs == 0x68000000u, "bus-off event stored with time");

    printf("-- 4. power cycle\n");
    power_on();
    r = rec(EV0);
    CHECK(r.occurrence == 4 && (r.status & DEM_UDS_STATUS_CDTC) && !(r.status & DEM_UDS_STATUS_TF) &&
          (r.status & DEM_UDS_STATUS_TNCTOC) && r.firstTs == 0x66000000u,
          "restored: occ 4, confirmed, TF cleared, TNCTOC set, first ts kept");
    CHECK(!Dem_AnyTestFailed() && Dem_GetConfirmedCount() == 2, "after restart: no active DTC, 2 confirmed");

    printf("-- 5. page swap (many occurrences)\n");
    for (i = 0; i < 40; i++) {
        Tst_TimeSrv_Configure(TRUE, 0x69000000u + (uint32)i, 1);
        pass(EV0); fail(EV0); run(20);
    }
    CHECK(Fee_GetSequence() >= 2, "page swap happened (sequence increased)");
    power_on();
    CHECK(rec(EV0).occurrence == 44 && rec(EV0).lastTs == 0x69000000u + 39u && rec(EV0).firstTs == 0x66000000u,
          "after swap + power cycle: occ 44, last ts correct, first ts kept");
    CHECK(rec(EVB).occurrence == 1 && rec(EVB).firstTs == 0x68000000u, "other DTC survived the swap");

    printf("-- 6. power loss while writing a record\n");
    pass(EV0); fail(EV0);
    sim_writeBudget = 5;                             /* torn after 5 half-words */
    run(20);
    sim_writeBudget = -1;
    power_on();
    CHECK(rec(EV0).occurrence == 44, "torn record ignored (CRC) -> previous record");
    pass(EV0); fail(EV0); run(20); power_on();
    CHECK(rec(EV0).occurrence == 45, "next write after the torn slot works");

    printf("-- 7. power loss at every point of a page swap\n");
    {
        static uint8 snap[SIM_FLASH_SIZE];
        uint32 seq0;
        int budget, okAll = 1, inSwap = 0;
        uint8 occBefore;
        power_on(); seq0 = Fee_GetSequence();
        for (;;) {                                   /* find the write that triggers a swap */
            memcpy(snap, sim_flash, sizeof snap);
            occBefore = rec(EV0).occurrence;
            pass(EV0); fail(EV0); run(20);
            if (Fee_GetSequence() != seq0) break;
        }
        for (budget = 0; budget < 260; budget += 3) {
            memcpy(sim_flash, snap, sizeof snap);
            power_on();
            pass(EV0); fail(EV0);
            sim_writeBudget = budget; run(20); sim_writeBudget = -1;
            if (Fee_GetSequence() == seq0) inSwap++;
            power_on();
            if (rec(EV0).occurrence < occBefore) okAll = 0;
            if (rec(EVB).occurrence != 1) okAll = 0;
        }
        CHECK(inSwap > 10, "power loss injected inside the swap many times");
        CHECK(okAll, "no DTC lost, occurrence never goes backwards");
        pass(EV0); fail(EV0); run(20); power_on();
        CHECK(rec(EV0).occurrence >= occBefore + 1u, "Fee keeps working after interrupted swaps");
    }

    printf("-- 8. UDS 0x19 / 0x14\n");
    power_on();
    Tst_TimeSrv_Configure(TRUE, 0x70000000u, 1);
    fail(EV0); run(30);
    n = UDS(0x19, 0x01, 0x08);
    CHECK(n == 6 && res[0] == 0x59 && res[1] == 0x01 && res[2] == 0x7F && res[3] == 0x01 && Lib_GetU16BE(&res[4]) == 2,
          "19 01 08 -> 59 01 7F 01 00 02");
    n = UDS(0x19, 0x01, 0x01);
    CHECK(n == 6 && Lib_GetU16BE(&res[4]) == 1, "19 01 01 (testFailed) -> 1");
    n = UDS(0x19, 0x02, 0x08);
    CHECK(n == 3 + 8 && Lib_GetU24BE(&res[3]) == dtc0 && (res[6] & 0x09) == 0x09 && Lib_GetU24BE(&res[7]) == DEM_DTC_CAN_BUSOFF,
          "19 02 08 -> 2 DTC, first one testFailed + confirmed");
    n = UDS(0x19, 0x04, (uint8)(dtc0 >> 16), (uint8)(dtc0 >> 8), (uint8)dtc0, 0x01);
    CHECK(n == 6 + 4 + 12 && res[6] == 0x01 && res[7] == 0x01 && res[8] == 0x01 && res[9] == 0x00,
          "19 04 DTC 01 -> snapshot 01, DID 0x0100, 12 B (multi-frame)");
    n = UDS(0x19, 0x06, (uint8)(dtc0 >> 16), (uint8)(dtc0 >> 8), (uint8)dtc0, 0xFF);
    CHECK(n == 18 && res[6] == 0x01 && res[7] >= 45 && res[8] == 0x10 && Lib_GetU32BE(&res[9]) == 0x66000000u &&
          res[13] == 0x11 && Lib_GetU32BE(&res[14]) == 0x70000000u, "19 06 DTC FF -> occurrence, first ts, last ts");
    n = UDS(0x19, 0x06, (uint8)(dtc0 >> 16), (uint8)(dtc0 >> 8), (uint8)dtc0, 0x10);
    CHECK(n == 11 && res[6] == 0x10, "19 06 DTC 10 -> first ts only");
    n = UDS(0x19, 0x04, 0x12, 0x34, 0x56, 0x01);
    CHECK(n == 3 && res[2] == 0x31, "19 04 unknown DTC -> NRC 31");
    n = UDS(0x19, 0x03);
    CHECK(n == 3 && res[2] == 0x12, "19 03 (not supported) -> NRC 12");
    n = UDS(0x19, 0x01);
    CHECK(n == 3 && res[2] == 0x13, "19 01 without mask -> NRC 13");
    n = UDS(0x14, 0x12, 0x34, 0x56);
    CHECK(n == 3 && res[2] == 0x31, "14 other group -> NRC 31");
    n = UDS(0x14, 0xFF, 0xFF, 0xFF);
    CHECK(n == 1 && res[0] == 0x54 && Tst_Uds_GetPendingCount() == 1, "14 FF FF FF -> 7F 14 78, then 54");
    n = UDS(0x19, 0x01, 0xFF);
    CHECK(n == 6 && Lib_GetU16BE(&res[4]) == Dem_GetNumberOfEvents(), "after clear: all events testNotCompleted (mask FF)");
    n = UDS(0x19, 0x01, 0x2F);
    CHECK(n == 6 && Lib_GetU16BE(&res[4]) == 0, "after clear: 0 DTC with mask 2F");
    power_on();
    CHECK(!nv(EV0, &r) && !nv(EVB, &r) && Dem_GetConfirmedCount() == 0, "after clear + power cycle: flash empty");

    printf("-- 9. limits\n");
    Tst_TimeSrv_Configure(TRUE, 0x71000000u, 1);
    for (i = 0; i < 260; i++) { pass(EVB); fail(EVB); run(15); }
    CHECK(rec(EVB).occurrence == 255, "occurrence saturates at 255");
    power_on();
    CHECK(rec(EVB).occurrence == 255 && Fee_GetActivePage() != 0xFF, "saturated value persisted, Fee still OK after many swaps");
    CHECK(Fls_IsAllowed(0x0800F800u, 32) && !Fls_IsAllowed(0x08004400u, 2) && !Fls_IsAllowed(0x08000000u, 2),
          "App: DTC area writable, App Header / Bootloader protected");

    printf("-- 10. UDS 0x23 ReadMemoryByAddress (phase 9: firmware backup)\n");
    {
        uint32 a; int ok = 1;
        for (a = 0; a < 0x400u; a++) sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE + a] = (uint8)(a * 7u + 3u);
        sim_flash[0x0800F7FF - SIM_FLASH_BASE] = 0xA5;
        n = UDS(0x23, 0x24, 0x08, 0x00, 0x44, 0x00, 0x01, 0x00);
        CHECK(n == 3 && res[0] == 0x7F && res[1] == 0x23 && res[2] == 0x7F, "Default session -> NRC 7F (Extended only)");
        n = UDS(0x10, 0x03);
        n = UDS(0x23, 0x24, 0x08, 0x00, 0x44, 0x00, 0x01, 0x00);
        for (a = 0; a < 256u; a++) if (res[1 + a] != (uint8)(a * 7u + 3u)) ok = 0;
        CHECK(n == 257 && res[0] == 0x63 && ok, "Extended: 23 24 08004400 0100 -> 63 + 256 bytes = flash content (multi-frame)");
        n = UDS(0x23, 0x24, 0x08, 0x00, 0xF7, 0xFF, 0x00, 0x01);
        CHECK(n == 2 && res[1] == 0xA5, "last byte of the application area readable");
        n = UDS(0x23, 0x24, 0x08, 0x00, 0xF7, 0xFF, 0x00, 0x02);
        CHECK(n == 3 && res[2] == 0x31, "range crossing into the DTC area -> NRC 31");
        n = UDS(0x23, 0x24, 0x08, 0x00, 0x00, 0x00, 0x00, 0x10);
        CHECK(n == 3 && res[2] == 0x31, "bootloader area -> NRC 31");
        n = UDS(0x23, 0x24, 0x08, 0x00, 0x43, 0xFF, 0x00, 0x02);
        CHECK(n == 3 && res[2] == 0x31, "OTA Flag area -> NRC 31");
        n = UDS(0x23, 0x24, 0x08, 0x00, 0xF8, 0x00, 0x00, 0x10);
        CHECK(n == 3 && res[2] == 0x31, "DTC area -> NRC 31");
        n = UDS(0x23, 0x24, 0x20, 0x00, 0x00, 0x00, 0x00, 0x10);
        CHECK(n == 3 && res[2] == 0x31, "RAM -> NRC 31");
        n = UDS(0x23, 0x24, 0x08, 0x00, 0x48, 0x00, 0x01, 0x01);
        CHECK(n == 3 && res[2] == 0x31, "257 bytes -> NRC 31 (max 256)");
        n = UDS(0x23, 0x24, 0x08, 0x00, 0x48, 0x00, 0x00, 0x00);
        CHECK(n == 3 && res[2] == 0x31, "0 bytes -> NRC 31");
        n = UDS(0x23, 0x44, 0x08, 0x00, 0x48, 0x00, 0x00, 0x00, 0x00, 0x10);
        CHECK(n == 3 && res[2] == 0x13, "other ALFID -> NRC 13");
        n = UDS(0x10, 0x01);
    }

    printf("DEM ECU%d: %d passed, %d failed\n", ECU_ID, t_pass, t_fail);
    return t_fail ? 1 : 0;
}
