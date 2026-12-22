/**
 * [TEST ONLY] Co-simulation: ESP32 gateway (CanIf -> Com -> Rte, TimeSync/StbM, Swc_DiagManager ->
 * CDD DiagTester) against the REAL STM32 application (Com, Dem/NvM/Fee, Dcm 19/14/22,
 * sensor SWC with simulated BMP280 / INA219).
 */
#include <cstring>
#include "cosim_common.h"
#include "EspBridge.h"
extern "C" {
#include "mock_mcal.h"
#include "BootIf.h"
#include "Flash_Layout.h"
#include "Ecu_Cfg.h"
#include "CanIf.h"
#include "CanTp.h"
#include "Can.h"
#include "Dcm.h"
#include "Com.h"
#include "NvM.h"
#include "Dem.h"
#include "IoHwAb.h"
#include "Rte.h"
#include "Crc.h"
#if (ECU_NUM_BMP280 > 0u)
#include "Cdd_Bmp280.h"
#endif
#if (ECU_HAS_INA219 == 1u)
#include "Cdd_Ina219.h"
#endif
}

int t_pass, t_fail;
static const uint32_t ESP_TIME = 0x67000000u;

static void tap(uint16 id, const uint8 *d) { EspBridge::canRx(id, d); }

static void step(void)
{
    sim_tick++;
    sim_bus_ms();
    Can_MainFunction_Write();
    Can_MainFunction_Read();
    CanTp_MainFunction();
    if (sim_tick % 10u == 0u) { Dcm_MainFunction(); Dem_MainFunction(); IoHwAb_MainFunction(); Com_MainFunctionTx(); }
    if (sim_tick % 100u == 0u) { Rte_MainFunction_100ms(); }
    EspBridge::tick();                                    /* ESP32 loop(): Swc_VehicleData */
}
static void run(int ms) { while (ms-- > 0) step(); }

static void powerOn(void)
{
    NvM_Init(); Dem_Init();
    CanIf_Init(); CanTp_Init(); Dcm_Init(DCM_DEFAULT_SESSION); Com_Init(); IoHwAb_Init();
#if (ECU_NUM_BMP280 > 0u)
    sim_bmp[0].inSpiMode = 0; sim_bmp[1].inSpiMode = 0;
    Cdd_Bmp280_Init();
#endif
#if (ECU_HAS_INA219 == 1u)
    Cdd_Ina219_Init();
#endif
    Rte_Start();
}

/* phase 8: find the notification of (kind, ecu, dtc), nullptr if none */
static EspBridge::Notification g_nt[10];
static const EspBridge::Notification *findNotif(uint8_t kind, uint8_t ecu, uint32_t dtc)
{
    int n = EspBridge::notifications(g_nt, 10);
    for (int i = 0; i < n; ++i) if (g_nt[i].kind == kind && g_nt[i].ecu == ecu && g_nt[i].dtc == dtc) return &g_nt[i];
    return nullptr;
}
static int countNotif(uint8_t kind)
{
    int n = EspBridge::notifications(g_nt, 10), c = 0;
    for (int i = 0; i < n; ++i) if (g_nt[i].kind == kind) ++c;
    return c;
}

static void sensorFault(bool on)
{
#if (ECU_NUM_BMP280 > 0u)
    if (on) { sim_bmp[1].present = 0; } else { sim_bmp_setup(1, 1, 0x58); sim_bmp[1].inSpiMode = 1; }
#else
    if (on) { sim_inaPresent = 0; } else { sim_ina_setup(1); }
#endif
}

int main()
{
    EspBridge::init(step);
    EspBridge::setTime(ESP_TIME, true);
    sim_tap = tap;
    printf("== COSIM ESP32 gateway <-> STM32 application, ECU%d ==\n", ECU_ID);
    sim_flash_erase_all();
    {
        BootIf_BootInfoType bi; memset(&bi, 0xFF, sizeof bi);
        bi.magic = BOOTINFO_MAGIC; bi.verMajor = 1; bi.verMinor = 0; bi.verPatch = 0; bi.ecuId = ECU_ID;
        memcpy(&sim_flash[BOOT_INFO_ADDR - SIM_FLASH_BASE], &bi, sizeof bi);
        BootIf_AppHeaderType h; memset(&h, 0, sizeof h);
        h.magic = APPHDR_MAGIC; h.headerVersion = APPHDR_VERSION; h.ecuId = ECU_ID; h.swVersion = 0x00010402u;
        h.headerCrc32 = Crc_CalculateCRC32((const uint8 *)&h, 28, 0, TRUE);
        memcpy(&sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE], &h, sizeof h);
    }
    sim_bmp_setup(0, 1, 0x58); sim_bmp_setup(1, 1, 0x58); sim_ina_setup(1); sim_irLevel = 0;
    sim_tick = 1000;
    powerOn();
    run(1000);

    EspBridge::Status s;
    const uint8_t other = uint8_t(ECU_ID % 3 + 1);
    printf("-- 1. periodic frames -> ESP32 CanIf -> Com -> Rte\n");
    EspBridge::readStatus(ECU_ID, s);
    CHECK(s.online && s.ver[0] == 1 && s.ver[1] == 4 && s.ver[2] == 2 && s.dtcConfirmed == 0, "ECU online, App version 1.4.2, no DTC");
    { EspBridge::Status o; EspBridge::readStatus(other, o); CHECK(!o.online && o.ver[0] == 0xFF, "other ECU offline (never received)"); }
#if (ECU_NUM_BMP280 > 0u)
    { EspBridge::Env e0, e1; EspBridge::readEnv(ECU_ID, 0, e0); EspBridge::readEnv(ECU_ID, 1, e1);
      CHECK(e0.valid && e0.tempC100 == 2508 && e0.pressPa == 100653u && e1.valid, "BMP280 #1 25.08 C / 100653 Pa, #2 valid");
      CHECK(s.ir == 1 && s.faults == 0, "IR obstacle = 1, no sensor fault"); }
#else
    { EspBridge::Pwr p; EspBridge::readPwr(p);
      CHECK(p.valid && p.busMv == 11400 && p.currentMa == 123 && p.powerMw == 620, "INA219 11400 mV 123 mA 620 mW");
      CHECK(s.ir == 0xFF, "MCU2 reports no IR"); }
#endif
    CHECK(EspBridge::unknownRx() == 0, "every ECU frame routed by CanIf (no unknown ID)");
    {
        bool always = true;
        for (int k = 0; k < 20; ++k) { run(37); EspBridge::Status o; EspBridge::readStatus(ECU_ID, o); always = always && o.online; }
        CHECK(always, "online at any phase between two 100 ms status frames");
        uint32_t saved = sim_tick;
        sim_tick += 600u;                                     /* ECU silent (power off) for 600 ms */
        EspBridge::Status o; EspBridge::readStatus(ECU_ID, o);
        CHECK(!o.online && o.ver[1] == 4, "no status frame for 600 ms -> offline (last values kept)");
        sim_tick = saved;
    }

    printf("-- 1b. Swc_VehicleData (phase 7): battery %%, tires, mirrors\n");
    {
        EspBridge::Vehicle v; EspBridge::readVehicle(v);
#if (ECU_ID == 2)
        CHECK(v.battValid && v.mv == 11400 && v.percent == 40 && !v.charging, "battery: 11.4 V 3S -> 40 %, not charging");
        CHECK(!v.tire[0].online && !v.tire[3].valid && !v.mirrorLeft && !v.mirrorRight, "no BMP280 / IR ECU online -> tires unknown, mirrors off");
        sim_inaReg[4] = (uint16)(-2000);                     /* -200 mA: charger connected */
        run(5000); EspBridge::readVehicle(v);
        CHECK(!v.charging, "-200 mA for 5 s -> not yet charging");
        run(5500); EspBridge::readVehicle(v);
        CHECK(v.charging && v.ma == -200, "-200 mA for 10 s -> charging");
        sim_inaReg[4] = 1234; run(4000); EspBridge::readVehicle(v);
        CHECK(!v.charging, "load again for 4 s -> not charging");
        sim_inaReg[2] = (uint16)((12600 / 4) << 3); run(3000); EspBridge::readVehicle(v);
        CHECK(v.percent == 100, "12.6 V -> 100 %");
        sim_inaReg[2] = (uint16)((11400 / 4) << 3); run(3000);
#else
        const int a = (ECU_ID == 1) ? 0 : 2, b = a + 1, o = (ECU_ID == 1) ? 2 : 0;
        CHECK(v.tire[a].ecu == ECU_ID && v.tire[a].idx == 0 && v.tire[b].idx == 1, "tire mapping: ECU1 = FL/FR, ECU3 = RL/RR (#1/#2)");
        CHECK(v.tire[a].online && v.tire[a].valid && v.tire[a].pressPa == 100653u && v.tire[a].tempC100 == 2508 && !v.tire[a].fault,
              "tire #1: 100.653 kPa, 25.08 C, valid");
        CHECK(v.tire[b].valid && !v.tire[b].fault, "tire #2 valid");
        CHECK(!v.tire[o].online && !v.tire[o].valid, "tires of the absent ECU: offline");
        CHECK((ECU_ID == 1) ? (v.mirrorLeft && !v.mirrorRight) : (v.mirrorRight && !v.mirrorLeft), "IR obstacle -> own mirror only");
        sim_irLevel = 1; run(300); EspBridge::readVehicle(v);
        CHECK(!v.mirrorLeft && !v.mirrorRight, "obstacle gone -> mirror off within 300 ms");
        sim_irLevel = 0; run(300);
        CHECK(!v.battValid, "battery invalid without ECU2");
#endif
    }

    printf("-- 2. identification (Swc_DiagManager -> CDD -> UDS 22)\n");
    {
        DiagTester::EcuInfo info;
        CHECK(EspBridge::readInfo(ECU_ID, info) && info.mode == 0 && info.appVer[1] == 4 && info.bootVer[0] == 1, "22 F1A0 F189 F180 -> App, 1.4.2, Boot 1.0.0");
        CHECK(!EspBridge::readInfo(other, info), "absent ECU -> timeout, no crash");
        EspBridge::setDiagBusy(true);
        DiagTester::DtcEntry e[DiagTester::MAX_DTC];
        CHECK(EspBridge::readDtcs(ECU_ID, e, DiagTester::MAX_DTC) == EspBridge::E_BUSY, "diag lock held (OTA) -> RTE_E_BUSY");
        EspBridge::setDiagBusy(false);
    }

    printf("-- 3. sensor fault -> DTC with the gateway time (TimeSync 0x6F0)\n");
    DiagTester::DtcEntry e[DiagTester::MAX_DTC];
    CHECK(EspBridge::readDtcs(ECU_ID, e, DiagTester::MAX_DTC) == 0, "no DTC at start");
#if (ECU_NUM_BMP280 > 0u)
    const uint32_t expDtc = 0x912013u;
#else
    const uint32_t expDtc = 0x921013u;
#endif
    sensorFault(true);
    run(600);
#if (ECU_ID != 2)
    { EspBridge::Vehicle v; EspBridge::readVehicle(v);
      CHECK(v.tire[(ECU_ID == 1) ? 1 : 3].fault && !v.tire[(ECU_ID == 1) ? 1 : 3].valid, "BMP280 #2 unplugged -> its tire: fault (blink) + invalid"); }
#endif
    EspBridge::readStatus(ECU_ID, s);
    CHECK(EspBridge::timeAnswers() == 1 && s.dtcConfirmed == 1 && s.dtcActive && s.faults != 0,
          "gateway answered 1 time request; status: 1 confirmed DTC, active, fault bit");
    {
        int n = EspBridge::readDtcs(ECU_ID, e, DiagTester::MAX_DTC);
        char txt[9]; if (n > 0) DiagTester::dtcToText(e[0].dtc, txt); else txt[0] = 0;
        printf("     DTC %s status %02X occ %u first %08X last %08X\n", txt, n > 0 ? e[0].status : 0, n > 0 ? e[0].occurrence : 0,
               n > 0 ? unsigned(e[0].firstTs) : 0, n > 0 ? unsigned(e[0].lastTs) : 0);
        CHECK(n == 1 && e[0].dtc == expDtc && (e[0].status & 0x09) == 0x09 && e[0].extValid && e[0].occurrence == 1 &&
              e[0].firstTs == ESP_TIME && e[0].lastTs == ESP_TIME && e[0].ffValid,
              "19 02/06/04 -> 1 DTC, testFailed+confirmed, occ 1, first = last = gateway time, freeze frame");
        CHECK(strcmp(txt, expDtc == 0x912013u ? "B1120-13" : "B1210-13") == 0, "DTC text for the IVI");
    }
    run(1000);   /* notification: status frame change -> 500 ms -> DTC read (~0.7 s after the fault) */
    {   /* phase 8: Swc_Notification read the DTC by itself after the status frame changed */
        const EspBridge::Notification *nt = findNotif(1, ECU_ID, expDtc);
        const uint8_t expPos = (ECU_ID == 1) ? 1 : ((ECU_ID == 3) ? 3 : 0xFF);
        if (nt) printf("     notification id %u ecu %u dtc %06X active %d read %d time %08X pos %u\n", nt->id, nt->ecu,
                       unsigned(nt->dtc), nt->active, nt->read, unsigned(nt->time), nt->pos);
        CHECK(nt && nt->active && !nt->read && nt->time == ESP_TIME && nt->pos == expPos && nt->occurrence == 1 &&
              EspBridge::unreadNotifications() >= 1,
              "notification: DTC item, 'Đang lỗi', unread, time = DTC time, tire position (FR / RR / none)");
    }
    sensorFault(false);
    run(2500);   /* re-init (<= 1 s) + debounce + 500 ms read delay */
    {
        const EspBridge::Notification *nt = findNotif(1, ECU_ID, expDtc);
        CHECK(nt && !nt->active && countNotif(1) == 1, "sensor OK again -> same item 'Đã hết' (no duplicate)");
    }
    EspBridge::setTimeTxEnabled(false);
    sensorFault(true);
    run(800);
    {
        int n = EspBridge::readDtcs(ECU_ID, e, DiagTester::MAX_DTC);
        CHECK(n == 1 && e[0].occurrence == 2 && e[0].firstTs == ESP_TIME && e[0].lastTs == DiagTester::DTC_TS_UNKNOWN,
              "0x6F0 lost -> 2nd occurrence with unknown time, first time kept");
    }
    EspBridge::setTimeTxEnabled(true);
    EspBridge::setTime(ESP_TIME + 500u, false);
    sensorFault(false); run(1500); sensorFault(true); run(800);
    {
        int n = EspBridge::readDtcs(ECU_ID, e, DiagTester::MAX_DTC);
        CHECK(n == 1 && e[0].occurrence == 3 && e[0].lastTs == DiagTester::DTC_TS_UNKNOWN, "gateway not NTP-synchronised -> unknown time");
    }

    printf("-- 4. clear DTC\n");
    sensorFault(false);
    run(2500);   /* re-init (<= 1 s) + debounce + 500 ms read delay */
    {
        const EspBridge::Notification *nt = findNotif(1, ECU_ID, expDtc);
        CHECK(nt && nt->occurrence == 3, "notification follows the occurrence counter (3)");
    }
    CHECK(EspBridge::clearDtcs(ECU_ID) == 0, "14 FFFFFF -> 7F 14 78 handled, then 54");
    EspBridge::notificationDtcCleared(ECU_ID);
    CHECK(countNotif(1) == 0, "after clear: DTC notifications of the ECU removed");
    CHECK(EspBridge::readDtcs(ECU_ID, e, DiagTester::MAX_DTC) == 0, "no DTC after clear");
    run(300);
    EspBridge::readStatus(ECU_ID, s);
    CHECK(s.dtcConfirmed == 0 && !s.dtcActive, "status frame: 0 DTC");
    run(1500);
    CHECK(countNotif(1) == 0, "re-read after clear confirms: no DTC notification comes back");

    printf("-- 5. phase 8: tire low pressure / battery low / ECU lost\n");
    EspBridge::setTime(ESP_TIME + 1000u, true);
#if (ECU_NUM_BMP280 > 0u)
    sim_bmp_set_adc_p(0, 450000);                        /* 94.6 kPa on BMP280 #1 */
    run(1500);
    {
        EspBridge::Vehicle v; EspBridge::readVehicle(v);
        const int t1 = (ECU_ID == 1) ? 0 : 2;
        CHECK(v.tire[t1].lowPressure && v.tire[t1].valid && !v.tire[t1].fault && v.tire[t1].pressPa < 95000u,
              "94.6 kPa -> tire lowPressure (blink), value still valid");
        const EspBridge::Notification *nt = findNotif(1, ECU_ID, 0x914116u);
        CHECK(nt && nt->active && nt->pos == t1 && nt->time == ESP_TIME + 1000u, "notification B1141-16 on the right tire");
    }
    sim_bmp_set_adc_p(0, 415148);
    run(1500);
    {
        EspBridge::Vehicle v; EspBridge::readVehicle(v);
        const EspBridge::Notification *nt = findNotif(1, ECU_ID, 0x914116u);
        CHECK(!v.tire[(ECU_ID == 1) ? 0 : 2].lowPressure && nt && !nt->active, "100.6 kPa -> blink stops, notification 'Đã hết'");
    }
#else
    sim_inaReg[2] = (uint16)((10500 / 4) << 3);          /* 3.5 V/cell -> ~4 % */
    run(4000);
    CHECK(countNotif(2) == 0, "battery < 20 % for < 5 s -> no notification yet");
    run(5000);
    {
        EspBridge::Vehicle v; EspBridge::readVehicle(v);
        int n = EspBridge::notifications(g_nt, 10);
        CHECK(v.percent < 20 && n > 0 && g_nt[0].kind == 2 && g_nt[0].active && !g_nt[0].read && g_nt[0].value == v.percent,
              "battery < 20 % for 5 s -> 'Pin yếu' notification on top");
    }
    sim_inaReg[4] = (uint16)(-2000);                     /* charger connected */
    run(11000);
    {
        int n = EspBridge::notifications(g_nt, 10);
        bool found = false;
        for (int i = 0; i < n; ++i) if (g_nt[i].kind == 2) found = !g_nt[i].active;
        CHECK(found && countNotif(2) == 1, "charging -> battery notification resolved (no duplicate)");
    }
    sim_inaReg[4] = 1234; sim_inaReg[2] = (uint16)((11400 / 4) << 3); run(3000);
#endif
    EspBridge::markAllRead();
    EspBridge::runGatewayOnly(1000);
    CHECK(findNotif(4, ECU_ID, 0) == nullptr, "ECU silent 1 s -> not yet reported");
    EspBridge::runGatewayOnly(1500);
    {
        const EspBridge::Notification *nt = findNotif(4, ECU_ID, 0);
        CHECK(nt && nt->active && !nt->read, "ECU silent > 2 s (power on, no OTA) -> 'MCUx mất kết nối'");
    }
    run(600);
    {
        const EspBridge::Notification *nt = findNotif(4, ECU_ID, 0);
        CHECK(nt && !nt->active && countNotif(4) == 1, "ECU back -> same item resolved");
    }

    printf("-- phase 9: update offer / OTA result events -> notification list (loop task)\n");
    {
        EspBridge::Notification nl[10];
        EspBridge::postUpdateOffer(ECU_ID, 2, 0, 0, 0, 0);
        int before = EspBridge::notifications(nl, 10);
        bool notYet = true;
        for (int i = 0; i < before; ++i) if (nl[i].kind == 5) notYet = false;
        run(300);
        int n = EspBridge::notifications(nl, 10);
        CHECK(notYet && n >= 1 && nl[0].kind == 5 && nl[0].ecu == ECU_ID && !nl[0].read && nl[0].active,
              "offer posted from another task appears only after the next Swc_Notification run, unread, active");
        uint16_t id = nl[0].id;
        EspBridge::postUpdateOffer(ECU_ID, 2, 0, 0, 1, 2); run(300);
        n = EspBridge::notifications(nl, 10);
        CHECK(nl[0].id == id && nl[0].value == 1, "accepted + ready -> same item updated");
        EspBridge::postOtaResult(ECU_ID, 2); EspBridge::postRemoveOffer(ECU_ID); run(300);
        n = EspBridge::notifications(nl, 10);
        bool offer = false; for (int i = 0; i < n; ++i) if (nl[i].kind == 5) offer = true;
        CHECK(nl[0].kind == 3 && nl[0].value == 2 && !offer, "OTA result RESTORED on top, offer removed");
        for (int k = 0; k < 12; ++k) EspBridge::postOtaResult(ECU_ID, 1);
        run(300);
        CHECK(EspBridge::notifications(nl, 10) == 10, "burst of 12 events: queue of 8 drops the rest, list stays <= 10, no crash");
    }

    printf("COSIM-APP ECU%d: %d passed, %d failed\n", ECU_ID, t_pass, t_fail);
    return t_fail ? 1 : 0;
}
