/**
 * [TEST ONLY] Co-simulation OTA: ESP32 gateway (CDD DiagTester OtaFlasher over CanIf) against the
 * REAL STM32 bootloader (Bootloader/, Services/, ECUAL/) on a simulated CAN bus with realistic
 * flash erase / program times. The running STM32 Application is emulated (22 F1A0, 10 03/02, 22 F189).
 */
#include <cstring>
#include "cosim_common.h"
#include "EspBridge.h"
#include "DiagTester_OtaFlasher.h"
extern "C" {
#include "mock_mcal.h"
#include "BootIf.h"
#include "Flash_Layout.h"
#include "Ecu_Cfg.h"
#include "CanIf.h"
#include "CanTp.h"
#include "Dcm.h"
#include "Can.h"
#include "Boot_Ctrl.h"
#include "Boot_Dcm.h"
}

int t_pass, t_fail;
static int appMode, appExt;
static uint32 appResetAt;

static void appReply(const uint8_t *p, uint8_t n)
{
    uint8_t f[8]; memset(f, 0xAA, 8); f[0] = n; memcpy(&f[1], p, n);
    sim_bus_inject_ecu(uint16(CANID_DIAG_RESP(ECU_ID)), f);
}
static void appHook(uint16 id, const uint8 *d)
{
    uint8_t n = d[0] & 0x0F;
    const uint8_t *q = &d[1];
    if ((d[0] >> 4) != 0 || n == 0) return;
    if (q[0] == 0x22 && n == 3 && q[1] == 0xF1 && q[2] == 0xA0) { uint8_t x[] = { 0x62, 0xF1, 0xA0, ECU_ID, 0 }; appReply(x, 5); }
    else if (q[0] == 0x22 && n == 3 && q[1] == 0xF1 && q[2] == 0x89) {
        uint8_t r[6] = { 0x62, 0xF1, 0x89 }; BootIf_ReadAppVersion(&r[3]); appReply(r, 6);
    }
    else if (q[0] == 0x10 && q[1] == 0x03) { uint8_t x[] = { 0x50, 0x03, 0, 0x32, 1, 0xF4 }; appExt = 1; appReply(x, 6); }
    else if (q[0] == 0x10 && q[1] == 0x02) {
        if (!appExt) { uint8_t x[] = { 0x7F, 0x10, 0x7E }; appReply(x, 3); return; }
        BootIf_SetProgRequest((uint8)ECU_ID);
        uint8_t x[] = { 0x50, 0x02, 0, 0x32, 1, 0xF4 }; appReply(x, 6);
        appResetAt = sim_tick + 5u;
    }
    else if (id != CANID_DIAG_FUNC_REQ) { uint8_t x[] = { 0x7F, q[0], 0x11 }; appReply(x, 3); }
}

static void tap(uint16 id, const uint8 *d) { EspBridge::canRx(id, d); }   /* ESP32 TWAI RX -> CanIf */

static Boot_DecisionType powerOn(void)
{
    Boot_DecisionType dec = Boot_Decide();
    sim_resetPending = 0; appResetAt = 0; appExt = 0;
    CanIf_Init();
    if (dec == BOOT_DECISION_JUMP_APP) {
        appMode = 1; sim_hook = appHook;
        sim_hookIds[0] = CANID_DIAG_PHYS_REQ(ECU_ID); sim_hookIds[1] = CANID_DIAG_FUNC_REQ;
    } else {
        appMode = 0; sim_hook = nullptr;
        CanTp_Init(); Boot_Dcm_Init();
        Dcm_Init(dec == BOOT_DECISION_STAY_PROG ? DCM_PROGRAMMING_SESSION : DCM_DEFAULT_SESSION);
    }
    return dec;
}

static void step(void)
{
    sim_tick++;
    sim_bus_ms();
    Can_MainFunction_Write();
    Can_MainFunction_Read();
    if (!appMode) { CanTp_MainFunction(); Dcm_MainFunction(); }
    if (appMode && appResetAt && sim_tick >= appResetAt) { sim_resetCount++; sim_resetPending = 1; }
    if (sim_resetPending) powerOn();
}

class Prog : public DiagTester::IOtaProgress {
public:
    void onStage(DiagTester::OtaStage s, const char *) override { stages.push_back(s); }
    void onBytes(uint32_t s, uint32_t t) override { lastSent = s; lastTotal = t; ++calls; }
    std::vector<DiagTester::OtaStage> stages; uint32_t lastSent = 0, lastTotal = 0, calls = 0;
};

static void factory(const std::vector<uint8_t> &ota)
{
    sim_flash_erase_all();
    BootIf_BootInfoType bi; memset(&bi, 0xFF, sizeof bi);
    bi.magic = BOOTINFO_MAGIC; bi.verMajor = 1; bi.verMinor = 0; bi.verPatch = 0; bi.ecuId = ECU_ID;
    memcpy(&sim_flash[BOOT_INFO_ADDR - SIM_FLASH_BASE], &bi, sizeof bi);
    if (!ota.empty()) memcpy(&sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE], ota.data(), ota.size());
    memset(&sim_flash[DTC_START_ADDR - SIM_FLASH_BASE], 0x5A, DTC_SIZE);      /* "stored DTCs" */
    sim_tick = 0; sim_resetCount = 0; sim_txFrames = 0; sim_eraseCount = 0; sim_stminViolations = 0;
    powerOn();
}

static uint32_t pendingSeen;
static DiagTester::OtaResult flash(const std::vector<uint8_t> &img, DiagTester::IOtaProgress &p, MemSource *srcOverride = nullptr)
{
    MemSource src(img.data(), uint32_t(img.size()));
    DiagTester::OtaHeader h;
    DiagTester::OtaImageError e = DiagTester::otaImageCheck(src, h);
    if (e != DiagTester::OTA_IMG_OK) { DiagTester::OtaResult r = { false, DiagTester::OTA_ST_CHECKING, 0, DiagTester::otaImageErrorText(e) }; return r; }
    DiagTester::Uds uds(EspBridge::link());
    DiagTester::OtaFlasher fl(uds, EspBridge::link());
    DiagTester::OtaResult r = fl.run(srcOverride ? *srcOverride : src, h, p);
    pendingSeen = uds.totalPending();
    return r;
}
static bool flashEquals(const std::vector<uint8_t> &img)
{
    return memcmp(&sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE], img.data(), img.size()) == 0;
}

int main(int argc, char **argv)
{
    (void)argc;
    std::vector<uint8_t> oldImg = loadFile(argv[1]);     /* v1.2.3 for this ECU   */
    std::vector<uint8_t> newImg = loadFile(argv[2]);     /* v2.0.0 for this ECU   */
    std::vector<uint8_t> wrong  = loadFile(argv[3]);     /* image for another ECU */
    EspBridge::init(step);
    sim_tap = tap;
    sim_flashTiming = 1;
    printf("== COSIM ESP32 gateway OTA <-> STM32 bootloader, ECU%d, OTA %u B ==\n", ECU_ID, unsigned(newImg.size()));

    printf("-- 1. OTA file checks on the ESP32 (before touching the ECU)\n");
    {
        MemSource s(newImg.data(), uint32_t(newImg.size())); DiagTester::OtaHeader h;
        CHECK(DiagTester::otaImageCheck(s, h) == DiagTester::OTA_IMG_OK && h.ecuId == ECU_ID && h.verMajor == 2, "valid file: header, ECU ID, version, CRC, vectors");
        std::vector<uint8_t> bad = newImg; bad[2000] ^= 1;
        MemSource s2(bad.data(), uint32_t(bad.size()));
        CHECK(DiagTester::otaImageCheck(s2, h) == DiagTester::OTA_IMG_APP_CRC, "1 bit flipped in App -> APP_CRC");
        bad = newImg; bad[10] ^= 1;
        MemSource s3(bad.data(), uint32_t(bad.size()));
        CHECK(DiagTester::otaImageCheck(s3, h) == DiagTester::OTA_IMG_HDR_CRC, "1 bit flipped in header -> HDR_CRC");
        std::vector<uint8_t> raw(newImg.begin() + 1024, newImg.end());
        MemSource s4(raw.data(), uint32_t(raw.size()));
        CHECK(DiagTester::otaImageCheck(s4, h) == DiagTester::OTA_IMG_MAGIC, "raw app .bin without header -> rejected");
        std::vector<uint8_t> cut(newImg.begin(), newImg.end() - 10);
        MemSource s5(cut.data(), uint32_t(cut.size()));
        CHECK(DiagTester::otaImageCheck(s5, h) == DiagTester::OTA_IMG_SIZE, "truncated file -> SIZE");
    }

    printf("-- 2. normal OTA: App v1.2.3 running -> v2.0.0\n");
    factory(oldImg);
    CHECK(appMode == 1, "start: App running");
    {
        Prog p;
        DiagTester::OtaResult r = flash(newImg, p);
        printf("     %s  [%u ms, ECU resets %d]\n", r.message, unsigned(sim_tick), sim_resetCount);
        CHECK(r.ok && appMode == 1 && flashEquals(newImg) && !BootIf_IsProgRequested((uint8)ECU_ID), "OTA ok, image in flash, App running, OTA Flag cleared");
        CHECK(p.lastSent == newImg.size() && p.calls == (newImg.size() + 255) / 256, "progress per 256 B block up to 100 %");
        CHECK(p.stages.size() == 6 && p.stages.back() == DiagTester::OTA_ST_DONE, "stages enter_boot/erasing/writing/verifying/rebooting/done");
        CHECK(sim_flash[DTC_START_ADDR - SIM_FLASH_BASE] == 0x5A && sim_flash[DTC_START_ADDR - SIM_FLASH_BASE + DTC_SIZE - 1] == 0x5A, "DTC area untouched");
        CHECK(sim_tick < 60000u, "OTA duration < 60 s");
        CHECK(sim_stminViolations == 0 && pendingSeen > 0, "ESP32 respects STmin, handled NRC 0x78 during erase");
    }

    printf("-- 3. random bus load\n");
    for (unsigned seed = 1; seed <= 3; ++seed) {
        sim_randomBus = 1; srand(seed);
        factory(oldImg);
        Prog p;
        DiagTester::OtaResult r = flash(newImg, p);
        char msg[80]; snprintf(msg, sizeof msg, "random bus seed %u -> OK (%u ms)", seed, unsigned(sim_tick));
        CHECK(r.ok && flashEquals(newImg), msg);
    }
    sim_randomBus = 0;

    printf("-- 4. ECU already in the bootloader (no valid App)\n");
    factory(std::vector<uint8_t>());
    { Prog p; DiagTester::OtaResult r = flash(newImg, p); CHECK(appMode == 1 && r.ok && flashEquals(newImg), "empty ECU -> OTA ok, App starts"); }

    printf("-- 5. lost responses -> 0x36 block repeated\n");
    factory(oldImg);
    {
        struct DropProg : Prog { void onBytes(uint32_t s, uint32_t t) override { Prog::onBytes(s, t);
            if (calls == 5 || calls == 40) sim_dropNextFromId = CANID_DIAG_RESP(ECU_ID); } } p;
        DiagTester::OtaResult r = flash(newImg, p);
        CHECK(r.ok && flashEquals(newImg), "2 dropped 76 responses -> repeated, no double write, OTA ok");
    }

    printf("-- 6. failures\n");
    factory(oldImg);
    { Prog p; DiagTester::OtaResult r = flash(wrong, p);
      CHECK(!r.ok && r.failedStage == DiagTester::OTA_ST_ENTER_BOOT && appMode == 1 && flashEquals(oldImg), "file for another ECU -> nobody answers, this ECU untouched"); }
    factory(oldImg);
    {
        Prog p;
        MemSource src(newImg.data(), uint32_t(newImg.size()));
        src.failFrom(8000);
        DiagTester::OtaResult r = flash(newImg, p, &src);
        CHECK(!r.ok && r.failedStage == DiagTester::OTA_ST_WRITING && appMode == 0 && BootIf_IsProgRequested((uint8)ECU_ID),
              "SPIFFS read error mid-transfer -> fail, ECU stays in bootloader, OTA Flag kept");
        for (int i = 0; i < 7000; ++i) step();
        CHECK(appMode == 0, "  tester gone + invalid App: ECU waits in the bootloader (no brick)");
        Prog p2; DiagTester::OtaResult r2 = flash(newImg, p2);
        CHECK(r2.ok && appMode == 1 && flashEquals(newImg), "  retry -> OK");
    }
    factory(oldImg);
    {
        struct CutProg : Prog { void onBytes(uint32_t s, uint32_t t) override { Prog::onBytes(s, t); if (calls == 20) sim_writeBudget = 0; } } cp;
        DiagTester::OtaResult r = flash(newImg, cp);
        sim_writeBudget = -1;
        sim_resetPending = 1; step();
        CHECK(!r.ok && appMode == 0, "ECU flash write fails (power loss) -> fail, bootloader after power cycle");
        Prog p2; DiagTester::OtaResult r2 = flash(newImg, p2);
        CHECK(r2.ok && flashEquals(newImg), "  retry after power loss -> OK");
    }
    {
        std::vector<uint8_t> forged = newImg; forged[1024 + 100] ^= 0xFF;
        factory(oldImg);
        uint32_t before = EspBridge::framesSent();
        Prog p; DiagTester::OtaResult r = flash(forged, p);
        CHECK(!r.ok && r.failedStage == DiagTester::OTA_ST_CHECKING && EspBridge::framesSent() == before && flashEquals(oldImg),
              "corrupted file -> rejected by the ESP32, no CAN frame sent");
    }

    printf("COSIM-BOOT ECU%d: %d passed, %d failed\n", ECU_ID, t_pass, t_fail);
    return t_fail ? 1 : 0;
}
