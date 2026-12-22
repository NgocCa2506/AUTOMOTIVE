/**
 * Host test (Bootloader image):
 *   A. the SAME OTA tester as board B (Test_Target/Ota_Tester.c) against the real
 *      bootloader stack; the running App is emulated (App behaviour is tested in test_app).
 *   B..D. negative / robustness cases with a synchronous UDS helper.
 */
#include <stdlib.h>
#include "sim_common.h"
#include "CanIf.h"
#include "CanTp.h"
#include "Dcm.h"
#include "Can.h"
#include "Fls.h"
#include "Tst_Uds.h"
#include "Ota_Tester.h"
#include "Boot_Ctrl.h"
#include "Boot_Dcm.h"

int t_pass, t_fail;
static int appMode, appExt;
static uint32 appResetAt;
static uint8 res[300];

/* ------------------------------------------------ emulated App (SF only) */
static void app_reply(const uint8 *p, uint8 n)
{
    uint8 f[8]; memset(f, 0xAA, 8); f[0] = n; memcpy(&f[1], p, n);
    sim_bus_inject(CANID_DIAG_RESP(ECU_ID), f);
}
static void app_hook(uint16 id, const uint8 *d)
{
    uint8 n = d[0] & 0x0F, r[8];
    const uint8 *q = &d[1];
    if ((d[0] >> 4) != 0 || n == 0) return;
    if (q[0] == 0x22 && n == 3 && q[1] == 0xF1 && q[2] == 0xA0) { uint8 x[] = {0x62,0xF1,0xA0,ECU_ID,0}; app_reply(x, 5); }
    else if (q[0] == 0x22 && n == 3 && q[1] == 0xF1 && q[2] == 0x89) {
        r[0]=0x62; r[1]=0xF1; r[2]=0x89; BootIf_ReadAppVersion(&r[3]); app_reply(r, 6);
    }
    else if (q[0] == 0x10 && q[1] == 0x03) { uint8 x[] = {0x50,0x03,0,0x32,1,0xF4}; appExt = 1; app_reply(x, 6); }
    else if (q[0] == 0x10 && q[1] == 0x02) {
        if (!appExt) { uint8 x[] = {0x7F,0x10,0x7E}; app_reply(x, 3); return; }
        BootIf_SetProgRequest((uint8)ECU_ID);
        { uint8 x[] = {0x50,0x02,0,0x32,1,0xF4}; app_reply(x, 6); }
        appResetAt = sim_tick + 5u;
    }
    else if (id != CANID_DIAG_FUNC_REQ) { uint8 x[] = {0x7F,q[0],0x11}; app_reply(x, 3); }
}

/* ------------------------------------------------------- ECU power on */
static Boot_DecisionType power_on(void)
{
    Boot_DecisionType d = Boot_Decide();
    sim_resetPending = 0; appResetAt = 0; appExt = 0;
    CanIf_Init();
    if (d == BOOT_DECISION_JUMP_APP) {
        appMode = 1; sim_hook = app_hook;
        sim_hookIds[0] = CANID_DIAG_PHYS_REQ(ECU_ID); sim_hookIds[1] = CANID_DIAG_FUNC_REQ;
    } else {
        appMode = 0; sim_hook = NULL;
        CanTp_Init(); Boot_Dcm_Init();
        Dcm_Init(d == BOOT_DECISION_STAY_PROG ? DCM_PROGRAMMING_SESSION : DCM_DEFAULT_SESSION);
    }
    return d;
}

static void step(int withScript)
{
    sim_tick++;
    sim_bus_ms();
    Can_MainFunction_Write();
    Can_MainFunction_Read();
    if (!appMode) { CanTp_MainFunction(); Dcm_MainFunction(); }
    Tst_Uds_MainFunction();
    if (withScript) Ota_Tester_MainFunction();
    if (appMode && appResetAt && sim_tick >= appResetAt) { sim_resetCount++; sim_resetPending = 1; }
    if (sim_resetPending) power_on();
}
static void run_ms(int ms) { while (ms-- > 0) step(0); }

static int uds(const uint8 *req, int len, uint32 timeout)
{
    uint16 n; const uint8 *r;
    Tst_Uds_Request(req, (uint16)len, FALSE, timeout);
    while (Tst_Uds_GetStatus() == TST_UDS_BUSY) step(0);
    if (Tst_Uds_GetStatus() != TST_UDS_DONE) return 0;
    r = Tst_Uds_GetResponse(&n); memcpy(res, r, n);
    return n;
}
#define UDS(...) ({ static const uint8 q_[] = { __VA_ARGS__ }; uds(q_, sizeof q_, 300); })

static uint8 *load(const char *p, long *n)
{
    FILE *f = fopen(p, "rb"); uint8 *b;
    if (!f) { printf("cannot open %s\n", p); exit(2); }
    fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET);
    b = malloc((size_t)*n); if (fread(b, 1, (size_t)*n, f) != (size_t)*n) exit(2); fclose(f);
    return b;
}

/* erase + 34 + 36.. + 37 + FF01 -> FF01 status, or -1 / -2 (stopped) */
static int download(const uint8 *img, long n, int block, long corruptAt, long stopAt)
{
    uint8 q[300]; long off; uint8 bsc = 1; int r;
    r = UDS(0x31, 0x01, 0xFF, 0x00);
    if (!(r == 5 && res[4] == 0)) return -1;
    q[0]=0x34; q[1]=0; q[2]=0x44; q[3]=0x08; q[4]=0x00; q[5]=0x44; q[6]=0x00;
    q[7]=(uint8)(n>>24); q[8]=(uint8)(n>>16); q[9]=(uint8)(n>>8); q[10]=(uint8)n;
    if (uds(q, 11, 300) != 4 || res[0] != 0x74) return -1;
    for (off = 0; off < n; off += block) {
        int len = (int)((n - off) > block ? block : (n - off));
        if (stopAt >= 0 && off >= stopAt) return -2;
        q[0] = 0x36; q[1] = bsc; memcpy(&q[2], &img[off], (size_t)len);
        if (corruptAt >= off && corruptAt < off + len) q[2 + corruptAt - off] ^= 0x01;
        r = uds(q, len + 2, 500);
        if (!(r == 2 && res[0] == 0x76 && res[1] == bsc)) return -1;
        bsc++;
    }
    if (UDS(0x37) != 1 || res[0] != 0x77) return -1;
    r = UDS(0x31, 0x01, 0xFF, 0x01);
    if (r != 5 || res[0] != 0x71) return -1;
    return res[4];
}

static void factory(const uint8 *ota, long n)
{
    sim_flash_erase_all(); sim_write_bootinfo();
    if (n > 0) memcpy(&sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE], ota, (size_t)n);
}

static int run_ota(const char *name, int randomBus, unsigned seed, const uint8 *fac, long facN)
{
    int ok;
    factory(fac, facN);
    memset(&sim_flash[DTC_START_ADDR - SIM_FLASH_BASE], 0x5A, DTC_SIZE);      /* "DTC data" */
    sim_tick = 0; sim_resetCount = 0; sim_txFrames = 0; sim_eraseCount = 0;
    sim_randomBus = randomBus; srand(seed);
    power_on();
    Tst_Uds_Init(); Ota_Tester_Init();
    while (Ota_Tester_GetResult() == TST_RUNNING && sim_tick < 200000u) step(1);
    ok = Ota_Tester_GetResult() == TST_PASSED && appMode && !sim_flag_set() &&
         memcmp(&sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE], Tst_OtaImage, Tst_OtaImageLen) == 0 &&
         sim_flash[DTC_START_ADDR - SIM_FLASH_BASE] == 0x5A && sim_flash[DTC_START_ADDR - SIM_FLASH_BASE + DTC_SIZE - 1] == 0x5A;
    printf("  %-32s : %s", name, ok ? "PASS" : "FAIL");
    if (Ota_Tester_GetResult() == TST_FAILED) printf(" (step %u)", Ota_Tester_GetFailedStep());
    printf("  [%u ms, %u frames, %d resets, %u pages erased]\n", sim_tick, sim_txFrames, sim_resetCount, sim_eraseCount);
    return ok;
}

int main(int argc, char **argv)
{
    long nFac, nWrong; int r, i; char nm[64];
    uint8 *fac   = load(argv[1], &nFac);     /* factory OTA (v1.2.3) for this ECU */
    uint8 *wrong = load(argv[2], &nWrong);   /* OTA for another ECU                 */
    Boot_DecisionType d;
    (void)argc;

    printf("== BOOT TEST (host) ECU%d, OTA %u B ==\n", ECU_ID, Tst_OtaImageLen);

    printf("-- A. OTA tester script (same code as board B)\n");
    CHECK(run_ota("ideal bus", 0, 0, fac, nFac), "full OTA incl. interrupted round, DTC area untouched");
    for (i = 1; i <= 5; i++) {
        snprintf(nm, sizeof nm, "random bus, seed %d", i);
        CHECK(run_ota(nm, 1, (unsigned)i, fac, nFac), "full OTA on random bus");
    }
    CHECK(run_ota("empty ECU (starts in Bootloader)", 0, 0, fac, 0), "OTA of an empty ECU");

    printf("-- B. Bootloader details\n");
    sim_randomBus = 0;
    factory(fac, 0); sim_tick = 0; sim_resetCount = 0;
    d = power_on(); Tst_Uds_Init();
    CHECK(d == BOOT_DECISION_STAY_NO_APP && !appMode, "blank App -> stay in Bootloader");
    r = UDS(0x22, 0xF1, 0xA0, 0xF1, 0x89, 0xF1, 0x80);
    CHECK(r == 15 && res[3] == ECU_ID && res[4] == 1 && res[7] == 0xFF && res[12] == 1 && res[13] == 0,
          "22 F1A0 F189 F180 -> mode 1, no App version, Boot 1.0.0");
    r = UDS(0x31, 0x01, 0xFF, 0x00);
    CHECK(r == 3 && res[2] == 0x7F, "31 in Default session -> NRC 7F");
    r = UDS(0x19, 0x01, 0xFF);
    CHECK(r == 3 && res[2] == 0x11, "19 in Bootloader -> NRC 11 (DTC services only in the App)");
    r = UDS(0x10, 0x02);
    CHECK(r == 6 && res[1] == 0x02, "10 02 in Bootloader (from Default) -> 50 02");
    r = UDS(0x34, 0x00, 0x44, 0x08, 0x00, 0x44, 0x00, 0x00, 0x00, 0x10, 0x00);
    CHECK(r == 3 && res[2] == 0x70, "34 before erase -> NRC 70");
    CHECK(Fls_Erase(0x08000000u, 0x400u) == E_NOT_OK && Fls_Write(0x08003FF0u, res, 2) == E_NOT_OK,
          "Fls: bootloader / Boot Info protected");
    CHECK(Fls_Write(0x0800F800u, res, 2) == E_NOT_OK, "Fls: bootloader cannot touch DTC area");
    r = UDS(0x31, 0x01, 0xFF, 0x00);
    CHECK(r == 5 && res[4] == 0 && Tst_Uds_GetPendingCount() >= 1, "31 FF00 -> 78 pending, then 71 .. 00");
    r = UDS(0x34, 0x00, 0x44, 0x08, 0x00, 0x48, 0x00, 0x00, 0x00, 0x10, 0x00);
    CHECK(r == 3 && res[2] == 0x31, "34 wrong address -> NRC 31");
    r = UDS(0x34, 0x00, 0x44, 0x08, 0x00, 0x44, 0x00, 0x00, 0x00, 0xB4, 0x01);
    CHECK(r == 3 && res[2] == 0x31, "34 size > 1 KB + 44 KB -> NRC 31");
    r = UDS(0x34, 0x00, 0x44, 0x08, 0x00, 0x44, 0x00, 0x00, 0x00, 0x04, 0x00);
    CHECK(r == 3 && res[2] == 0x31, "34 size = header only -> NRC 31");
    r = UDS(0x31, 0x01, 0xFF, 0x01);
    CHECK(r == 3 && res[2] == 0x24, "FF01 before download -> NRC 24");
    {
        uint8 q[258]; memset(q, 0x11, sizeof q);
        r = UDS(0x34, 0x00, 0x44, 0x08, 0x00, 0x44, 0x00, 0x00, 0x00, 0x08, 0x00);
        CHECK(r == 4 && res[0] == 0x74 && res[3] == 0x02, "34 OK -> max block length 0x0102");
        q[0] = 0x36; q[1] = 0x02;
        r = uds(q, 258, 300);
        CHECK(r == 3 && res[2] == 0x73, "36 wrong BSC -> NRC 73");
        q[1] = 0x01; r = uds(q, 258, 300);
        CHECK(r == 2 && res[1] == 0x01, "36 BSC 01 -> 76 01");
        q[2] = 0x22; r = uds(q, 258, 300);
        CHECK(r == 2 && res[1] == 0x01, "36 repeated BSC 01 (lost response) -> 76 01, ignored");
        r = UDS(0x37);
        CHECK(r == 3 && res[2] == 0x24, "37 before all data -> NRC 24");
        CHECK(Fls_IsBlank(APP_HEADER_START_ADDR, 0x400u) == TRUE, "header bytes kept in RAM, not in flash");
    }

    printf("-- C. FF01 rules + OTA Flag\n");
    factory(fac, nFac); BootIf_SetProgRequest((uint8)ECU_ID);
    d = power_on();
    CHECK(d == BOOT_DECISION_STAY_PROG && sim_flag_set(), "OTA Flag -> Programming session, flag kept");
    r = download(wrong, nWrong, 256, -1, -1);
    CHECK(r == 1 && Fls_IsBlank(APP_HEADER_START_ADDR, 0x400u) && sim_flag_set(),
          "image of another ECU -> FF01 status 01, header not written, flag kept");
    r = download(fac, nFac, 256, 2000, -1);
    CHECK(r == 1 && Fls_IsBlank(APP_HEADER_START_ADDR, 0x400u) && sim_flag_set(),
          "1 bit corrupted in App -> FF01 status 01, header not written, flag kept");
    r = download(fac, nFac, 256, 10, -1);
    CHECK(r == 1 && sim_flag_set(), "1 bit corrupted in header -> FF01 status 01");
    r = download(fac, nFac, 130, -1, -1);
    CHECK(r == 0 && !sim_flag_set() && BootIf_CheckApp((uint8)ECU_ID) == BOOTIF_APP_OK,
          "130-byte blocks (header split over blocks) -> OK, header written, flag cleared");
    r = UDS(0x31, 0x01, 0xFF, 0x01);
    CHECK(r == 3 && res[2] == 0x24, "FF01 a second time -> NRC 24");
    r = UDS(0x11, 0x01); run_ms(20);
    CHECK(r == 2 && appMode, "11 01 -> reset -> App runs");

    printf("-- D. Robustness\n");
    factory(fac, nFac); BootIf_SetProgRequest((uint8)ECU_ID); power_on();
    r = download(fac, nFac, 256, -1, 8000);
    sim_resetPending = 1; run_ms(1);                       /* power loss */
    CHECK(r == -2 && !appMode && sim_flag_set(), "power loss during 36 -> Bootloader again, flag kept");
    r = UDS(0x22, 0xF1, 0x89);
    CHECK(r == 6 && res[3] == 0xFF, "  App version FF FF FF (no header)");
    sim_resetCount = 0; run_ms(6000);
    r = UDS(0x22, 0xF1, 0x86);
    CHECK(sim_resetCount == 0 && r == 4 && res[3] == 0x01 && !appMode,
          "S3 timeout with invalid App -> no reset, Default session, still in Bootloader");
    r = UDS(0x10, 0x02);
    r = download(fac, nFac, 256, -1, -1);
    CHECK(r == 0, "retry after power loss -> OK");

    factory(fac, nFac); BootIf_SetProgRequest((uint8)ECU_ID); power_on();
    sim_resetCount = 0; run_ms(5200);
    CHECK(sim_resetCount == 1 && appMode && !sim_flag_set(),
          "10 02 but tester gone (App still valid) -> S3 -> flag cleared -> App");
    factory(fac, nFac); BootIf_SetProgRequest((uint8)ECU_ID); power_on();
    r = UDS(0x10, 0x01); run_ms(20);
    CHECK(r == 6 && appMode && !sim_flag_set(), "10 01 in Bootloader with valid App -> flag cleared -> App");

    printf("BOOT ECU%d: %d passed, %d failed\n", ECU_ID, t_pass, t_fail);
    return t_fail ? 1 : 0;
}
