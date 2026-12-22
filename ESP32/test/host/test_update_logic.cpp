/* [TEST ONLY] Unit test of lib/Swc/src/Update_Logic with a scripted environment (all branches).
 * The same logic runs against the real STM32 bootloader in STM32/Test_Host/cosim (cosim_update). */
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "Update_Logic.h"
using namespace Upd;

static int pass = 0, fail = 0;
#define CHECK(c, m) do { if (c) { ++pass; printf("  [PASS] %s\n", m); } else { ++fail; printf("  [FAIL] %s (line %d)\n", m, __LINE__); } } while (0)

struct Env : IEnv {
    bool backupOk = true, updateOk = true, refetchOk = true;
    std::vector<DiagTester::OtaStage> script;     /* result of each flash(UPDATE): OTA_ST_DONE = ok */
    bool restoreOk = true, trialOk = true, trialRestoreOk = true;
    int flashU = 0, flashB = 0, trials = 0, promoted = 0, refetch = 0;
    bool inProg = false; int inProgSets = 0;
    std::vector<std::string> steps;
    bool verifyFile(uint8_t ecu, Slot s, DiagTester::OtaHeader &h) override {
        h.ecuId = ecu;
        if (s == SLOT_BACKUP) { h.verMajor = 1; h.verMinor = 0; h.verPatch = 0; return backupOk; }
        h.verMajor = 1; h.verMinor = 0; h.verPatch = 1; return updateOk;
    }
    bool refetchUpdate(uint8_t) override { ++refetch; if (refetchOk) updateOk = true; return refetchOk; }
    DiagTester::OtaResult flash(uint8_t, Slot s) override {
        DiagTester::OtaResult r = { true, DiagTester::OTA_ST_DONE, 0, "ok" };
        if (s == SLOT_BACKUP) { ++flashB; if (!restoreOk) { r.ok = false; r.failedStage = DiagTester::OTA_ST_WRITING; r.nrc = 0x72; } return r; }
        DiagTester::OtaStage st = (size_t(flashU) < script.size()) ? script[flashU] : DiagTester::OTA_ST_DONE;
        ++flashU;
        if (st != DiagTester::OTA_ST_DONE) { r.ok = false; r.failedStage = st; r.nrc = 0x71; }
        return r;
    }
    bool trial(uint8_t, const uint8_t v[3], uint32_t) override { ++trials; return v[2] == 1 ? trialOk : trialRestoreOk; }
    void promoteUpdate(uint8_t) override { ++promoted; }
    void setInProgress(uint8_t, bool on) override { inProg = on; ++inProgSets; }
    void onStep(uint8_t, const char *s) override { steps.push_back(s); }
};

int main()
{
    printf("== ESP32 Update_Logic ==\n");
    Version v;
    CHECK(parseVersion("1.2.3", v) && v.v[0] == 1 && v.v[2] == 3, "parse 1.2.3");
    CHECK(parseVersion("mcu2-10.0.255", v) && v.v[0] == 10 && v.v[2] == 255, "parse mcu2-10.0.255");
    CHECK(!parseVersion("1.2", v) && !parseVersion("1.2.3x", v) && !parseVersion("1.2.256", v) && !parseVersion(nullptr, v), "reject bad versions");
    const uint8_t a[3] = { 1, 2, 3 }, b[3] = { 1, 10, 0 }, u[3] = { 0xFF, 0xFF, 0xFF };
    CHECK(compareVersion(a, b) < 0 && compareVersion(b, a) > 0 && compareVersion(a, a) == 0, "compare 1.2.3 < 1.10.0 (numeric, not text)");
    CHECK(versionUnknown(u) && !versionUnknown(a), "FF.FF.FF = unknown");
    uint8_t ce; Version cv;
    CHECK(catalogRow(2, "1.0.1", "x.bin", ce, cv) && ce == 2 && cv.v[2] == 1, "catalog: columns ecu / version");
    CHECK(catalogRow(0, "mcu3-2.1.0", "ota_mcu3_v2.1.0.bin", ce, cv) && ce == 3 && cv.v[1] == 1, "catalog: old row, ECU from name, version mcu3-2.1.0");
    CHECK(catalogRow(0, nullptr, "ota_mcu1_v1.4.2.bin", ce, cv) && ce == 1 && cv.v[0] == 1 && cv.v[2] == 2, "catalog: everything from the file name");
    CHECK(!catalogRow(0, "1.0.0", "firmware.bin", ce, cv) && !catalogRow(4, "1.0.0", "a", ce, cv) && !catalogRow(1, "abc", "ota_mcu1.bin", ce, cv),
          "catalog: rows without ECU / version ignored");
    bool sel[4] = { false, true, true, true }; uint8_t o3[3];
    CHECK(updateOrder(sel, o3) == 3 && o3[0] == 1 && o3[1] == 3 && o3[2] == 2, "order MCU1 -> MCU3 -> MCU2");
    bool sel2[4] = { false, false, true, false };
    CHECK(updateOrder(sel2, o3) == 1 && o3[0] == 2, "only MCU2");

    { Env e; Outcome r = updateEcu(e, 1);
      CHECK(r.result == R_UPDATED && e.flashU == 1 && e.promoted == 1 && !e.inProg && r.ver[2] == 1, "happy path -> UPDATED, promoted, flag cleared"); }
    { Env e; e.backupOk = false; Outcome r = updateEcu(e, 1);
      CHECK(r.result == R_NO_BACKUP && e.flashU == 0 && e.inProgSets == 0, "no backup -> refused before any change"); }
    { Env e; e.updateOk = false; e.refetchOk = false; Outcome r = updateEcu(e, 1);
      CHECK(r.result == R_NOT_READY && e.flashU == 0, "no update file, no download -> NOT_READY"); }
    { Env e; e.updateOk = false; Outcome r = updateEcu(e, 1);
      CHECK(r.result == R_UPDATED && e.refetch == 1, "update file broken -> downloaded again first"); }
    { Env e; e.script = { DiagTester::OTA_ST_ENTER_BOOT }; Outcome r = updateEcu(e, 1);
      CHECK(r.result == R_KEPT_OLD && e.flashU == 1 && e.flashB == 0 && !e.inProg, "fail entering boot -> KEPT_OLD, no retry, no restore"); }
    { Env e; e.script = { DiagTester::OTA_ST_WRITING, DiagTester::OTA_ST_ENTER_BOOT, DiagTester::OTA_ST_DONE }; Outcome r = updateEcu(e, 1);
      CHECK(r.result == R_UPDATED && r.attempts == 3, "after the erase an ENTER_BOOT failure is retried (not KEPT_OLD)"); }
    { Env e; e.script = { DiagTester::OTA_ST_ERASING, DiagTester::OTA_ST_WRITING, DiagTester::OTA_ST_VERIFYING }; Outcome r = updateEcu(e, 2);
      CHECK(r.result == R_RESTORED && r.attempts == 3 && e.flashB == 1 && !e.inProg && r.ver[2] == 0, "3 failures -> RESTORED 1.0.0");
      CHECK(e.steps.size() == 3 && e.steps[0] == "retrying" && e.steps[2] == "restoring", "steps: retrying x2, restoring"); }
    { Env e; e.script = { DiagTester::OTA_ST_REBOOTING }; Outcome r = updateEcu(e, 1);
      CHECK(r.result == R_RESTORED && r.attempts == 1 && e.flashU == 1, "new App does not start -> restore at once (no retry)"); }
    { Env e; e.trialOk = false; Outcome r = updateEcu(e, 1);
      CHECK(r.result == R_RESTORED && e.flashU == 1 && e.promoted == 0, "trial failed -> RESTORED, not promoted"); }
    { Env e; e.script = { DiagTester::OTA_ST_WRITING, DiagTester::OTA_ST_WRITING, DiagTester::OTA_ST_WRITING }; e.restoreOk = false;
      Outcome r = updateEcu(e, 3);
      CHECK(r.result == R_NEEDS_SERVICE && e.inProg && Upd::versionUnknown(r.ver), "restore fails too -> NEEDS_SERVICE, flag kept");
      e.restoreOk = true; r = recoverEcu(e, 3);
      CHECK(r.result == R_RESTORED && !e.inProg, "recoverEcu -> RESTORED, flag cleared"); }
    { Env e; e.trialRestoreOk = false; e.trialOk = false; Outcome r = updateEcu(e, 1);
      CHECK(r.result == R_NEEDS_SERVICE, "backup flashed but does not run -> NEEDS_SERVICE"); }
    { Env e; e.script = { DiagTester::OTA_ST_WRITING }; e.refetchOk = false;
      struct E2 : Env { int n = 0; bool verifyFile(uint8_t ecu, Slot s, DiagTester::OtaHeader &h) override {
          bool r = Env::verifyFile(ecu, s, h); if (s == SLOT_UPDATE && n++ > 0) return false; return r; } } e2;
      e2.script = e.script; e2.refetchOk = false; Outcome r = updateEcu(e2, 1);
      CHECK(r.result == R_RESTORED && r.attempts == 1, "file broken before the retry, no Wi-Fi -> restore instead of a blind retry"); }
    { Env e; Policy p = { 0, 10000 }; e.script = { DiagTester::OTA_ST_WRITING }; Outcome r = updateEcu(e, 1, p);
      CHECK(r.result == R_RESTORED && r.attempts == 1, "policy retries 0 -> 1 attempt"); }
    printf("UPDATE-LOGIC: %d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
