/**
 * [TEST ONLY] Co-simulation phase 9: ESP32 update policy (Swc/Update_Logic) + firmware backup
 * (CDD DiagTester_Backup, UDS 0x23) against the REAL STM32 bootloader, realistic flash timing.
 * The running Application is emulated with a small ISO-TP server (22, 10 01/02/03, 23 multi-frame).
 * A "crashing" application (answers nothing) is emulated to test the trial run + rollback.
 */
#include <cstring>
#include <vector>
#include <string>
#include "cosim_common.h"
#include "EspBridge.h"
#include "DiagTester_Backup.h"
#include "Update_Logic.h"
extern "C" {
#include "mock_mcal.h"
#include "BootIf.h"
#include "Flash_Layout.h"
#include "Ecu_Cfg.h"
#include "CanIf.h"
#include "CanTp.h"
#include "Dcm.h"
#include "Can.h"
#include "Crc.h"
#include "Boot_Ctrl.h"
#include "Boot_Dcm.h"
}

int t_pass, t_fail;
static int appMode, appExt;
static uint32 windowEnd;                        /* bootloader window (BOOT_WINDOW_MS) running   */
static bool unplugged;                          /* ECU disconnected from the bus                */
static int powerCycles;
static uint32 appResetAt;
static uint32_t crashCrc;                       /* App with this CRC "crashes" (silent) */
static std::vector<uint8_t> txPend;             /* emulated App: multi-frame response waiting for FC */

/* ------------------------------------------------ emulated App with ISO-TP server */
static void appSend(const uint8_t *p, uint16_t n)
{
    uint8_t f[8]; memset(f, 0xAA, 8);
    if (n <= 7) { f[0] = uint8_t(n); memcpy(&f[1], p, n); sim_bus_inject_ecu(uint16(CANID_DIAG_RESP(ECU_ID)), f); return; }
    f[0] = uint8_t(0x10 | (n >> 8)); f[1] = uint8_t(n); memcpy(&f[2], p, 6);
    sim_bus_inject_ecu(uint16(CANID_DIAG_RESP(ECU_ID)), f);
    txPend.assign(p + 6, p + n);
}
static void appFlowControl()
{
    uint8_t sn = 1; size_t off = 0;
    while (off < txPend.size()) {                 /* BS 0 / STmin 0 from the tester: all CFs */
        uint8_t f[8]; memset(f, 0xAA, 8);
        size_t k = txPend.size() - off; if (k > 7) k = 7;
        f[0] = uint8_t(0x20 | sn); memcpy(&f[1], &txPend[off], k);
        sim_bus_inject_ecu(uint16(CANID_DIAG_RESP(ECU_ID)), f);
        off += k; sn = uint8_t((sn + 1) & 0x0F);
    }
    txPend.clear();
}
static bool appCrashed()
{
    BootIf_AppHeaderType h;
    return BootIf_ReadHeader(&h) == E_OK && h.appCrc32 == crashCrc;
}
static std::vector<uint8_t> rxBuf;             /* emulated App: multi-frame request being received */
static size_t rxExp;
static void appRequest(uint16 id, const uint8_t *q, uint8_t n);
static void appHook(uint16 id, const uint8 *d)
{
    if (appCrashed()) return;
    uint8_t pci = d[0] >> 4;
    if (pci == 3) { if (!txPend.empty()) appFlowControl(); return; }
    if (pci == 1) {                               /* FF: answer FC CTS BS 0 STmin 1 (like the STM32 CanTp) */
        rxExp = size_t(((d[0] & 0x0F) << 8) | d[1]);
        rxBuf.assign(d + 2, d + 8);
        uint8_t fc[8] = { 0x30, 0x00, 0x01, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA };
        sim_bus_inject_ecu(uint16(CANID_DIAG_RESP(ECU_ID)), fc);
        return;
    }
    if (pci == 2) {
        if (rxExp == 0) return;
        size_t k = rxExp - rxBuf.size(); if (k > 7) k = 7;
        rxBuf.insert(rxBuf.end(), d + 1, d + 1 + k);
        if (rxBuf.size() >= rxExp) { std::vector<uint8_t> r = rxBuf; rxExp = 0; appRequest(id, r.data(), uint8_t(r.size())); }
        return;
    }
    uint8_t n = d[0] & 0x0F;
    if (pci != 0 || n == 0) return;
    appRequest(id, &d[1], n);
}
static void appRequest(uint16 id, const uint8_t *q, uint8_t n)
{
    if (q[0] == 0x22 && n == 3 && q[1] == 0xF1 && q[2] == 0xA0) { uint8_t x[] = { 0x62, 0xF1, 0xA0, ECU_ID, 0 }; appSend(x, 5); }
    else if (q[0] == 0x22 && n == 3 && q[1] == 0xF1 && q[2] == 0x89) {
        uint8_t r[6] = { 0x62, 0xF1, 0x89 }; BootIf_ReadAppVersion(&r[3]); appSend(r, 6);
    }
    else if (q[0] == 0x10 && q[1] == 0x01) { uint8_t x[] = { 0x50, 0x01, 0, 0x32, 1, 0xF4 }; appExt = 0; appSend(x, 6); }
    else if (q[0] == 0x10 && q[1] == 0x03) { uint8_t x[] = { 0x50, 0x03, 0, 0x32, 1, 0xF4 }; appExt = 1; appSend(x, 6); }
    else if (q[0] == 0x10 && q[1] == 0x02) {
        if (!appExt) { uint8_t x[] = { 0x7F, 0x10, 0x7E }; appSend(x, 3); return; }
        BootIf_SetProgRequest((uint8)ECU_ID);
        uint8_t x[] = { 0x50, 0x02, 0, 0x32, 1, 0xF4 }; appSend(x, 6);
        appResetAt = sim_tick + 5u;
    }
    else if (q[0] == 0x23 && n == 8 && q[1] == 0x24) {          /* same rules as STM32 Services/Dcm_Mem.c */
        uint32_t a = (uint32_t(q[2]) << 24) | (uint32_t(q[3]) << 16) | (uint32_t(q[4]) << 8) | q[5];
        uint16_t l = uint16_t((q[6] << 8) | q[7]);
        if (!appExt) { uint8_t x[] = { 0x7F, 0x23, 0x7F }; appSend(x, 3); return; }
        if (l == 0 || l > 256 || a < APP_HEADER_START_ADDR || a + l > APP_START_ADDR + APP_MAX_SIZE) {
            uint8_t x[] = { 0x7F, 0x23, 0x31 }; appSend(x, 3); return;
        }
        std::vector<uint8_t> r(1 + l); r[0] = 0x63;
        memcpy(&r[1], &sim_flash[a - SIM_FLASH_BASE], l);
        appSend(r.data(), uint16_t(r.size()));
    }
    else if (id != CANID_DIAG_FUNC_REQ) { uint8_t x[] = { 0x7F, q[0], 0x11 }; appSend(x, 3); }
}

static void tap(uint16 id, const uint8 *d) { EspBridge::canRx(id, d); }

static void swallow(uint16, const uint8 *) {}
static void startApp()
{
    appMode = 1; sim_hook = appHook;
    sim_hookIds[0] = CANID_DIAG_PHYS_REQ(ECU_ID); sim_hookIds[1] = CANID_DIAG_FUNC_REQ;
}
/* = Bootloader/Boot_Main.c: with a valid App the bootloader serves UDS for BOOT_WINDOW_MS first */
static Boot_DecisionType powerOn(void)
{
    Boot_DecisionType dec = Boot_Decide();
    sim_resetPending = 0; appResetAt = 0; appExt = 0; txPend.clear(); rxBuf.clear(); rxExp = 0; windowEnd = 0;
    CanIf_Init();
    if (unplugged) {                              /* nothing reaches the ECU */
        appMode = 1; sim_hook = swallow;
        sim_hookIds[0] = CANID_DIAG_PHYS_REQ(ECU_ID); sim_hookIds[1] = CANID_DIAG_FUNC_REQ;
        return dec;
    }
    appMode = 0; sim_hook = nullptr;
    CanTp_Init(); Boot_Dcm_Init();
    Dcm_Init(dec == BOOT_DECISION_STAY_PROG ? DCM_PROGRAMMING_SESSION : DCM_DEFAULT_SESSION);
    if (dec == BOOT_DECISION_JUMP_APP) windowEnd = sim_tick + BOOT_WINDOW_MS;
    return dec;
}

static void step(void)
{
    sim_tick++;
    sim_bus_ms();
    Can_MainFunction_Write();
    Can_MainFunction_Read();
    if (!appMode) { CanTp_MainFunction(); Dcm_MainFunction(); }
    if (windowEnd && sim_tick >= windowEnd) {
        windowEnd = 0;
        if (Boot_WindowHold(Dcm_GetActiveSession()) == FALSE) startApp();
    }
    if (appMode && appResetAt && sim_tick >= appResetAt) { sim_resetCount++; sim_resetPending = 1; }
    if (sim_resetPending) powerOn();
}

/* ------------------------------------------------ ESP32 side: storage + env (like Swc_UpdateManager) */
class VecSink : public DiagTester::IBackupSink {
public:
    std::vector<uint8_t> data;
    bool begin(uint32_t n) override { data.assign(n, 0); return true; }
    bool write(uint32_t off, const uint8_t *d, uint32_t n) override {
        if (off + n > data.size()) return false;
        memcpy(&data[off], d, n); return true;
    }
};

struct SimPower : DiagTester::IPowerControl {
    bool powerCycle() override { ++powerCycles; for (int i = 0; i < 300; ++i) step(); sim_resetPending = 1; step(); return true; }
};
static SimPower simPower;

class SimEnv : public Upd::IEnv {
public:
    std::vector<uint8_t> file[2];        /* SLOT_UPDATE, SLOT_BACKUP (SPIFFS) */
    std::vector<uint8_t> server;         /* Supabase copy of the update       */
    bool     haveServer = true;
    uint32_t readFailFrom = 0xFFFFFFFFu; /* SPIFFS read error during the update transfer */
    int      flashes = 0, refetches = 0;
    bool     inProgress = false;
    std::vector<std::string> steps;

    bool verifyFile(uint8_t ecu, Upd::Slot s, DiagTester::OtaHeader &h) override {
        if (file[s].empty()) return false;
        MemSource m(file[s].data(), uint32_t(file[s].size()));
        return DiagTester::otaImageCheck(m, h) == DiagTester::OTA_IMG_OK && h.ecuId == ecu;
    }
    bool refetchUpdate(uint8_t) override { ++refetches; if (!haveServer) return false; file[Upd::SLOT_UPDATE] = server; return true; }
    DiagTester::OtaResult flash(uint8_t ecu, Upd::Slot s) override {
        ++flashes;
        MemSource m(file[s].data(), uint32_t(file[s].size()));
        if (s == Upd::SLOT_UPDATE) m.failFrom(readFailFrom);
        DiagTester::OtaHeader h;
        MemSource chk(file[s].data(), uint32_t(file[s].size()));
        if (DiagTester::otaImageCheck(chk, h) != DiagTester::OTA_IMG_OK || h.ecuId != ecu) {
            DiagTester::OtaResult r = { false, DiagTester::OTA_ST_CHECKING, 0, "bad file" }; return r;
        }
        struct NoProg : DiagTester::IOtaProgress { void onStage(DiagTester::OtaStage, const char *) override {} void onBytes(uint32_t, uint32_t) override {} } np;
        DiagTester::Uds uds(EspBridge::link());
        DiagTester::OtaFlasher fl(uds, EspBridge::link());
        fl.setPowerControl(&simPower);
        return fl.run(m, h, np);
    }
    bool trial(uint8_t ecu, const uint8_t ver[3], uint32_t ms) override {
        for (uint32_t i = 0; i < ms; ++i) step();
        DiagTester::Uds uds(EspBridge::link()); uds.setEcu(ecu);
        uint8_t r[16]; static const uint8_t q[] = { 0x22, 0xF1, 0x89 };
        int n = uds.request(q, sizeof(q), r, sizeof(r));
        return n == 6 && r[3] == ver[0] && r[4] == ver[1] && r[5] == ver[2];
    }
    void promoteUpdate(uint8_t) override { file[Upd::SLOT_BACKUP] = file[Upd::SLOT_UPDATE]; file[Upd::SLOT_UPDATE].clear(); }
    void setInProgress(uint8_t, bool on) override { inProgress = on; }
    void onStep(uint8_t, const char *st) override { steps.push_back(st); }
};

static std::vector<uint8_t> oldImg, newImg, badImg;

static void factory()
{
    sim_flash_erase_all();
    BootIf_BootInfoType bi; memset(&bi, 0xFF, sizeof bi);
    bi.magic = BOOTINFO_MAGIC; bi.verMajor = 1; bi.verMinor = 0; bi.verPatch = 0; bi.ecuId = ECU_ID;
    memcpy(&sim_flash[BOOT_INFO_ADDR - SIM_FLASH_BASE], &bi, sizeof bi);
    memcpy(&sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE], oldImg.data(), oldImg.size());
    memset(&sim_flash[DTC_START_ADDR - SIM_FLASH_BASE], 0x5A, DTC_SIZE);
    sim_tick = 0; sim_resetCount = 0; sim_writeBudget = -1; sim_dropNextFromId = 0; unplugged = false; powerCycles = 0;
    powerOn();
    for (int i = 0; i < 200; ++i) step();         /* past the boot window */
}
static bool flashHolds(const std::vector<uint8_t> &img)
{
    return memcmp(&sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE], img.data(), img.size()) == 0;
}
static bool runsVersion(uint8_t a, uint8_t b, uint8_t c)
{
    if (!appMode || appCrashed()) return false;
    uint8_t v[3]; BootIf_ReadAppVersion(v);
    return v[0] == a && v[1] == b && v[2] == c;
}
static bool backupOf(SimEnv &env)
{
    VecSink sink; DiagTester::OtaHeader h;
    DiagTester::Uds uds(EspBridge::link());
    if (DiagTester::readFirmware(uds, ECU_ID, sink, h) != DiagTester::BACKUP_OK) return false;
    env.file[Upd::SLOT_BACKUP] = sink.data;
    return true;
}
static SimEnv freshEnv()
{
    SimEnv e;
    e.file[Upd::SLOT_UPDATE] = newImg; e.server = newImg;
    return e;
}

int main(int argc, char **argv)
{
    (void)argc;
    oldImg = loadFile(argv[1]); newImg = loadFile(argv[2]); badImg = loadFile(argv[3]);
    { MemSource m(badImg.data(), uint32_t(badImg.size())); DiagTester::OtaHeader h; DiagTester::otaImageCheck(m, h); crashCrc = h.appCrc32; }
    EspBridge::init(step);
    sim_tap = tap;
    sim_flashTiming = 1;
    printf("== COSIM phase 9: backup 0x23 + update policy / rollback <-> STM32 bootloader, ECU%d ==\n", ECU_ID);

    printf("-- 1. firmware backup with UDS 0x23 (ECU keeps running)\n");
    factory();
    {
        VecSink sink; DiagTester::OtaHeader h;
        DiagTester::Uds uds(EspBridge::link());
        uint32_t t0 = sim_tick;
        DiagTester::BackupError e = DiagTester::readFirmware(uds, ECU_ID, sink, h);
        printf("     backup %u B in %u ms (%s)\n", unsigned(sink.data.size()), unsigned(sim_tick - t0), DiagTester::backupErrorText(e));
        CHECK(e == DiagTester::BACKUP_OK && sink.data == oldImg, "backup = byte for byte the factory OTA file");
        CHECK(h.ecuId == ECU_ID && h.verMajor == 1 && h.verMinor == 2 && h.verPatch == 3, "header of the backup: ECU, version 1.2.3");
        MemSource m(sink.data.data(), uint32_t(sink.data.size())); DiagTester::OtaHeader h2;
        CHECK(DiagTester::otaImageCheck(m, h2) == DiagTester::OTA_IMG_OK, "backup passes the OTA file check (CRC, vectors)");
        CHECK(appMode && sim_resetCount == 0 && flashHolds(oldImg), "ECU still runs its App, flash untouched");
        DiagTester::Uds u2(EspBridge::link()); u2.setEcu(ECU_ID);
        uint8_t r[8]; static const uint8_t q[] = { 0x22, 0xF1, 0x86 };
        (void)u2.request(q, sizeof q, r, sizeof r);
        CHECK(!appExt, "back in the default session after the backup");
    }

    printf("-- 2. update OK -> trial 10 s -> new version, update becomes the backup\n");
    factory();
    {
        SimEnv env = freshEnv(); CHECK(backupOf(env), "backup made");
        Upd::Outcome o = Upd::updateEcu(env, ECU_ID);
        printf("     %s, attempts %u, %u ms\n", o.msg, o.attempts, unsigned(sim_tick));
        CHECK(o.result == Upd::R_UPDATED && o.attempts == 1 && runsVersion(2, 0, 0) && flashHolds(newImg), "R_UPDATED, v2.0.0 runs");
        CHECK(env.file[Upd::SLOT_BACKUP] == newImg && env.file[Upd::SLOT_UPDATE].empty() && !env.inProgress, "backup = new version, in-progress cleared");
        CHECK(sim_flash[DTC_START_ADDR - SIM_FLASH_BASE] == 0x5A, "DTC area untouched");
    }

    printf("-- 3. transfer fails every time -> 3 attempts -> previous version restored\n");
    factory();
    {
        SimEnv env = freshEnv(); backupOf(env);
        env.readFailFrom = 6000;
        Upd::Outcome o = Upd::updateEcu(env, ECU_ID);
        printf("     %s, attempts %u, %u ms\n", o.msg, o.attempts, unsigned(sim_tick));
        CHECK(o.result == Upd::R_RESTORED && o.attempts == 3, "R_RESTORED after 1 try + 2 retries");
        CHECK(runsVersion(1, 2, 3) && flashHolds(oldImg) && !BootIf_IsProgRequested((uint8)ECU_ID), "v1.2.3 runs again, never left in the bootloader");
        CHECK(o.ver[0] == 1 && o.ver[2] == 3 && !env.inProgress && !env.file[Upd::SLOT_UPDATE].empty(), "outcome: running 1.2.3; update kept for 'retry'");
    }

    printf("-- 4. transfer fails once -> retry succeeds\n");
    factory();
    {
        SimEnv env = freshEnv(); backupOf(env);
        struct OnceEnv : SimEnv { DiagTester::OtaResult flash(uint8_t e, Upd::Slot s) override {
            if (s == Upd::SLOT_UPDATE && flashes == 0) readFailFrom = 9000; else readFailFrom = 0xFFFFFFFFu;
            return SimEnv::flash(e, s); } } oe;
        oe.file[0] = env.file[0]; oe.file[1] = env.file[1]; oe.server = newImg;
        Upd::Outcome o = Upd::updateEcu(oe, ECU_ID);
        CHECK(o.result == Upd::R_UPDATED && o.attempts == 2 && runsVersion(2, 0, 0), "R_UPDATED on the 2nd attempt");
    }

    printf("-- 5. stored update file corrupted -> re-download before the retry\n");
    factory();
    {
        struct CorruptEnv : SimEnv { DiagTester::OtaResult flash(uint8_t e, Upd::Slot s) override {
            if (s == Upd::SLOT_UPDATE && flashes == 0) { readFailFrom = 7000; DiagTester::OtaResult r = SimEnv::flash(e, s);
                file[Upd::SLOT_UPDATE][3000] ^= 0x55; readFailFrom = 0xFFFFFFFFu; return r; }
            return SimEnv::flash(e, s); } } ce;
        ce.file[0] = newImg; ce.server = newImg; backupOf(ce);
        Upd::Outcome o = Upd::updateEcu(ce, ECU_ID);
        CHECK(o.result == Upd::R_UPDATED && ce.refetches == 1 && runsVersion(2, 0, 0), "file CRC wrong -> fetched again -> R_UPDATED");
        factory();
        CorruptEnv c2; c2.file[0] = newImg; c2.server = newImg; c2.haveServer = false; backupOf(c2);
        o = Upd::updateEcu(c2, ECU_ID);
        CHECK(o.result == Upd::R_RESTORED && o.attempts == 1 && runsVersion(1, 2, 3), "no Wi-Fi to re-download -> no blind retry, restored");
    }

    printf("-- 6. new firmware does not start (silent) -> rollback at once\n");
    factory();
    {
        SimEnv env; env.file[Upd::SLOT_UPDATE] = badImg; env.server = badImg; backupOf(env);
        Upd::Outcome o = Upd::updateEcu(env, ECU_ID);
        printf("     result %d attempts %u ver %u.%u.%u flashes %d appMode %d\n", o.result, o.attempts, o.ver[0], o.ver[1], o.ver[2], env.flashes, appMode);
        CHECK(o.result == Upd::R_RESTORED && o.attempts == 1 && runsVersion(1, 2, 3), "new App silent -> backup flashed -> 1.2.3 runs");
        bool sawTrial = false, sawRestore = false;
        for (auto &s : env.steps) { if (s == "trial") sawTrial = true; if (s == "restoring") sawRestore = true; }
        (void)sawTrial;
        CHECK(sawRestore && env.flashes == 2, "new App does not start -> no retry of the same file, 'restoring' reported");
        CHECK(powerCycles == 1, "hung App caught in the bootloader window after 1 power-cycle (relay)");
    }

    printf("-- 7. ECU unplugged before the erase -> old version kept, no retry\n");
    factory();
    {
        SimEnv env = freshEnv(); backupOf(env);
        unplugged = true; sim_resetPending = 1; step();
        Upd::Outcome o = Upd::updateEcu(env, ECU_ID);
        unplugged = false; sim_resetPending = 1; step(); for (int i = 0; i < 200; ++i) step();
        CHECK(o.result == Upd::R_KEPT_OLD && o.attempts == 1 && env.flashes == 1 && flashHolds(oldImg) && !env.inProgress,
              "R_KEPT_OLD, flash untouched, 1 attempt (after trying the power-cycle)");
        CHECK(runsVersion(1, 2, 3), "plugged again -> 1.2.3 runs");
    }

    printf("-- 7b. running App hung before the update -> forced into the bootloader -> updated\n");
    factory();
    {
        SimEnv env = freshEnv(); backupOf(env);
        uint32_t saveCrc = crashCrc;
        BootIf_AppHeaderType h; BootIf_ReadHeader(&h); crashCrc = h.appCrc32;      /* running App silent */
        Upd::Outcome o = Upd::updateEcu(env, ECU_ID);
        crashCrc = saveCrc;
        CHECK(o.result == Upd::R_UPDATED && powerCycles == 1 && runsVersion(2, 0, 0), "power-cycle + 10 02 in the window -> R_UPDATED");
    }

    printf("-- 8. update AND restore fail (flash broken) -> needs service -> recovered at the next start\n");
    factory();
    {
        SimEnv env = freshEnv(); backupOf(env);
        struct BrokenEnv : SimEnv { DiagTester::OtaResult flash(uint8_t e, Upd::Slot s) override {
            if (flashes == 0) sim_writeBudget = 30;          /* flash dies during the 1st transfer */
            return SimEnv::flash(e, s); } } be;
        be.file[0] = env.file[0]; be.file[1] = env.file[1]; be.server = newImg;
        Upd::Outcome o = Upd::updateEcu(be, ECU_ID);
        CHECK(o.result == Upd::R_NEEDS_SERVICE && be.inProgress && !appMode, "R_NEEDS_SERVICE, ECU in bootloader, in-progress mark kept");
        sim_writeBudget = -1;                                 /* repaired / next power cycle */
        sim_resetPending = 1; step();
        CHECK(!appMode, "power cycle: still in the bootloader (no valid App)");
        o = Upd::recoverEcu(be, ECU_ID);
        CHECK(o.result == Upd::R_RESTORED && runsVersion(1, 2, 3) && !be.inProgress, "recoverEcu at start -> backup flashed, 1.2.3 runs");
    }

    printf("-- 9. refused without a verified backup / update\n");
    factory();
    {
        SimEnv env = freshEnv();
        Upd::Outcome o = Upd::updateEcu(env, ECU_ID);
        CHECK(o.result == Upd::R_NO_BACKUP && env.flashes == 0, "no backup -> R_NO_BACKUP, ECU not touched");
        backupOf(env); env.file[Upd::SLOT_BACKUP][2000] ^= 1;
        o = Upd::updateEcu(env, ECU_ID);
        CHECK(o.result == Upd::R_NO_BACKUP, "corrupted backup -> R_NO_BACKUP");
        backupOf(env); env.file[Upd::SLOT_UPDATE].clear(); env.haveServer = false;
        o = Upd::updateEcu(env, ECU_ID);
        CHECK(o.result == Upd::R_NOT_READY && env.flashes == 0 && flashHolds(oldImg), "no update file, no server -> R_NOT_READY");
        std::vector<uint8_t> other = newImg; other[6] = uint8_t(ECU_ID % 3 + 1);
        env.file[Upd::SLOT_UPDATE] = other;
        o = Upd::updateEcu(env, ECU_ID);
        CHECK(o.result == Upd::R_NOT_READY, "file of another ECU -> R_NOT_READY");
    }

    printf("COSIM-UPDATE ECU%d: %d passed, %d failed\n", ECU_ID, t_pass, t_fail);
    return t_fail ? 1 : 0;
}
