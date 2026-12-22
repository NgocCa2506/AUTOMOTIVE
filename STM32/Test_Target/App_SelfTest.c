/**
 * @file    App_SelfTest.c
 * @brief   [TEST ONLY] Steps (number = LED blink count on failure):
 *
 *   ---- phase 2/3: diagnostics + hand-over --------------------------------
 *   1  3E 00                      -> 7E 00
 *   2  22 F1A0                    -> ECU ID, mode 0 (App)
 *   3  22 F189                    -> App version from App Header (= Makefile VERSION)
 *   4  22 F180                    -> Bootloader version from Boot Info (1.0.0)
 *   5  10 03                      -> 50 03 00 32 01 F4
 *   6  22 F186 F1A0 F189          -> multi-frame response
 *   7  22 + 5 DIDs (11 B)         -> multi-frame request + response
 *   8  3E 80 functional           -> no response
 *   9  22 1234                    -> 7F 22 31
 *  10  99                         -> 7F 99 11
 *  11  99 functional              -> no response
 *  12  10 01                      -> 50 01 ...
 *  13  10 02 (from Default)       -> 7F 10 7E
 *  14  10 03                      -> 50 03 ...
 *  15  10 02                      -> 50 02, OTA Flag written, MCU resets
 *      ---- Bootloader: Programming session, LED 500 ms toggle, nobody talks,
 *           S3 5 s -> App valid -> clear OTA Flag -> reset -> App
 *  16  (local) OTA Flag cleared by the bootloader
 *  17  22 F186                    -> 01
 *  18  22 F1A0                    -> mode 0 (App running again)
 *   ---- phase 4: sensors ---------------------------------------------------
 *   MCU1 / MCU3                          MCU2
 *  19  22 0101 BMP280 #1 valid, plausible   19  22 0201 INA219 valid, plausible
 *  20  22 0102 BMP280 #2 valid, plausible   20  (local) DATA0 + STATUS frames on CAN
 *  21  22 0103 IR readable (0 / 1)
 *  22  (local) DATA0 + DATA1 + STATUS frames on CAN, values = DIDs
 *   ---- phase 5: DTC (MCU1/3 step N, MCU2 step N-2) ------------------------
 *  23 / 21  14 FF FF FF            -> 54 (all DTCs cleared, 7F 14 78 allowed)
 *  24 / 22  (local) inject CAN bus-off DTC (Dem FAILED) - the time server answers 0x66000000
 *  25 / 23  (local) the ECU sent a time request on 0x6F0+n
 *  26 / 24  19 06 C07388 FF        -> confirmed, occurrence 1, first = last = 0x66000000
 *  27 / 25  19 04 C07388 01        -> freeze frame (snapshot 01, DID 0x0100, 12 B)
 *  28 / 26  19 02 08               -> list contains C07388
 *  29 / 27  11 01                  -> 51 01, MCU resets (power cycle of the DTC memory)
 *  30 / 28  19 06 C07388 01        -> still confirmed, occurrence 1 (read back from flash)
 *  31 / 29  14 FF FF FF            -> 54
 *  32 / 30  19 06 C07388 FF        -> not confirmed, occurrence 0, timestamps FFFFFFFF
 */
#include "App_SelfTest.h"
#include "Tst_Script.h"
#include "Tst_ComMon.h"
#include "Tst_TimeSrv.h"
#include "BootIf.h"
#include "Dem.h"
#include "Dem_Cfg.h"
#include "Ecu_Cfg.h"
#include "Lib.h"

#define T  ((uint8)TST_TARGET)
#define STAGE_IDLE        0x0000u
#define STAGE_RESUME(i)   ((uint16)(0xB000u | (uint16)(i)))
#define STAGE_IS_RESUME(s) (((s) & 0xFF00u) == 0xB000u)

#ifndef APP_VER_MAJOR
#define APP_VER_MAJOR 1
#define APP_VER_MINOR 0
#define APP_VER_PATCH 0
#endif

/* Plausibility limits (BMP280 operating range, INA219 32 V range) */
#define CHK_T_MIN   (-4000)
#define CHK_T_MAX   (8500)
#define CHK_P_MIN   30000u
#define CHK_P_MAX   110000u
#define CHK_V_MAX   26000u

#if (ECU_NUM_BMP280 > 0u)
  #define P5_FIRST   22u          /* index of the first phase 5 step */
#else
  #define P5_FIRST   20u
#endif
#define IDX_AFTER_BOOT    15u                 /* step 16 */
#define IDX_AFTER_RESET   (P5_FIRST + 7u)     /* step after 11 01 */

/* ------------------------------------------------ phase 2/3 data */
static const uint8 rq3E00[]  = { 0x3E, 0x00 };
static const uint8 rs3E00[]  = { 0x7E, 0x00 };
static const uint8 rq3E80[]  = { 0x3E, 0x80 };
static const uint8 rqF1A0[]  = { 0x22, 0xF1, 0xA0 };
static const uint8 rsF1A0[]  = { 0x62, 0xF1, 0xA0, T, 0x00 };
static const uint8 rqF189[]  = { 0x22, 0xF1, 0x89 };
static const uint8 rsF189[]  = { 0x62, 0xF1, 0x89, APP_VER_MAJOR, APP_VER_MINOR, APP_VER_PATCH };
static const uint8 rqF180[]  = { 0x22, 0xF1, 0x80 };
static const uint8 rsF180[]  = { 0x62, 0xF1, 0x80, BOOT_SW_VERSION_MAJOR, BOOT_SW_VERSION_MINOR, BOOT_SW_VERSION_PATCH };
static const uint8 rq1003[]  = { 0x10, 0x03 };
static const uint8 rs1003[]  = { 0x50, 0x03, 0x00, 0x32, 0x01, 0xF4 };
static const uint8 rq1001[]  = { 0x10, 0x01 };
static const uint8 rs1001[]  = { 0x50, 0x01, 0x00, 0x32, 0x01, 0xF4 };
static const uint8 rq1002[]  = { 0x10, 0x02 };
static const uint8 rs1002[]  = { 0x50, 0x02, 0x00, 0x32, 0x01, 0xF4 };
static const uint8 rsNrc107E[] = { 0x7F, 0x10, 0x7E };
static const uint8 rqF186[]  = { 0x22, 0xF1, 0x86 };
static const uint8 rsF186_1[] = { 0x62, 0xF1, 0x86, 0x01 };
static const uint8 rqMulti1[] = { 0x22, 0xF1, 0x86, 0xF1, 0xA0, 0xF1, 0x89 };
static const uint8 rsMulti1[] = { 0x62, 0xF1, 0x86, 0x03, 0xF1, 0xA0, T, 0x00,
                                  0xF1, 0x89, APP_VER_MAJOR, APP_VER_MINOR, APP_VER_PATCH };
static const uint8 rqMulti2[] = { 0x22, 0xF1, 0x86, 0xF1, 0xA0, 0xF1, 0x89, 0xF1, 0x86, 0xF1, 0xA0 };
static const uint8 rsMulti2[] = { 0x62, 0xF1, 0x86, 0x03, 0xF1, 0xA0, T, 0x00,
                                  0xF1, 0x89, APP_VER_MAJOR, APP_VER_MINOR, APP_VER_PATCH,
                                  0xF1, 0x86, 0x03, 0xF1, 0xA0, T, 0x00 };
static const uint8 rqBadDid[] = { 0x22, 0x12, 0x34 };
static const uint8 rsNrc2231[] = { 0x7F, 0x22, 0x31 };
static const uint8 rqUnknown[] = { 0x99 };
static const uint8 rsNrc9911[] = { 0x7F, 0x99, 0x11 };

static void    St_StageBoot(void)   { Tst_Stage_Write(STAGE_RESUME(IDX_AFTER_BOOT)); }
static void    St_StageReset(void)  { Tst_Stage_Write(STAGE_RESUME(IDX_AFTER_RESET)); }
static boolean St_FlagCleared(void) { return (BootIf_IsProgRequested((uint8)ECU_ID) == FALSE) ? TRUE : FALSE; }

/* ------------------------------------------------ phase 4 checks */
#if (ECU_NUM_BMP280 > 0u)
static const uint8 rq0101[] = { 0x22, 0x01, 0x01 };
static const uint8 rq0102[] = { 0x22, 0x01, 0x02 };
static const uint8 rq0103[] = { 0x22, 0x01, 0x03 };
static uint8 st_env[2][7];

static boolean St_EnvOk(const uint8 *r, uint16 len, uint8 didLo, uint8 idx)
{
    sint32 t;
    uint32 p;
    if ((len != 10u) || (r[0] != 0x62u) || (r[1] != 0x01u) || (r[2] != didLo)) { return FALSE; }
    t = (sint32)(sint16)Lib_GetU16BE(&r[3]);
    p = Lib_GetU32BE(&r[5]);
    Lib_MemCopy(st_env[idx], &r[3], 7u);
    return ((r[9] == 1u) && (t >= CHK_T_MIN) && (t <= CHK_T_MAX) && (p >= CHK_P_MIN) && (p <= CHK_P_MAX)) ? TRUE : FALSE;
}
static boolean St_Chk0101(const uint8 *r, uint16 len) { return St_EnvOk(r, len, 0x01u, 0u); }
static boolean St_Chk0102(const uint8 *r, uint16 len) { return St_EnvOk(r, len, 0x02u, 1u); }
static boolean St_Chk0103(const uint8 *r, uint16 len)
{
    return ((len == 4u) && (r[0] == 0x62u) && (r[3] <= 1u)) ? TRUE : FALSE;
}
static boolean St_ComFrames(void)
{
    const uint8 *d0 = Tst_ComMon_GetLast(0u);
    const uint8 *d1 = Tst_ComMon_GetLast(1u);
    const uint8 *st = Tst_ComMon_GetLast(2u);
    if ((Tst_ComMon_GetCount(0u) < 5u) || (Tst_ComMon_GetCount(1u) < 5u) || (Tst_ComMon_GetCount(2u) < 5u)) {
        return FALSE;
    }
    if ((d0[6] != 1u) || (d1[6] != 1u) || (st[6] != 0u) || (st[0] > 1u)) { return FALSE; }
    if (((Lib_GetU32BE(&d0[2]) + 500u) < Lib_GetU32BE(&st_env[0][2])) ||
        (Lib_GetU32BE(&d0[2]) > (Lib_GetU32BE(&st_env[0][2]) + 500u))) { return FALSE; }
    return ((st[3] == APP_VER_MAJOR) && (st[4] == APP_VER_MINOR) && (st[5] == APP_VER_PATCH)) ? TRUE : FALSE;
}
#endif

#if (ECU_HAS_INA219 == 1u)
static const uint8 rq0201[] = { 0x22, 0x02, 0x01 };
static boolean St_Chk0201(const uint8 *r, uint16 len)
{
    if ((len != 10u) || (r[0] != 0x62u) || (r[1] != 0x02u) || (r[2] != 0x01u)) { return FALSE; }
    return ((r[9] == 1u) && (Lib_GetU16BE(&r[3]) <= CHK_V_MAX)) ? TRUE : FALSE;
}
static boolean St_ComFrames(void)
{
    const uint8 *d0 = Tst_ComMon_GetLast(0u);
    const uint8 *st = Tst_ComMon_GetLast(2u);
    if ((Tst_ComMon_GetCount(0u) < 5u) || (Tst_ComMon_GetCount(1u) != 0u) || (Tst_ComMon_GetCount(2u) < 5u)) {
        return FALSE;   /* DATA1 must NOT be sent by MCU2 */
    }
    if ((d0[6] != 1u) || (st[6] != 0u) || (st[0] != 0xFFu)) { return FALSE; }
    return ((st[3] == APP_VER_MAJOR) && (st[4] == APP_VER_MINOR) && (st[5] == APP_VER_PATCH)) ? TRUE : FALSE;
}
#endif

/* ------------------------------------------------ phase 5 checks */
#define DTC_B0  ((uint8)(DEM_DTC_CAN_BUSOFF >> 16))
#define DTC_B1  ((uint8)(DEM_DTC_CAN_BUSOFF >> 8))
#define DTC_B2  ((uint8)DEM_DTC_CAN_BUSOFF)

static const uint8 rq14[]     = { 0x14, 0xFF, 0xFF, 0xFF };
static const uint8 rs14[]     = { 0x54 };
static const uint8 rq1906FF[] = { 0x19, 0x06, DTC_B0, DTC_B1, DTC_B2, 0xFF };
static const uint8 rq190401[] = { 0x19, 0x04, DTC_B0, DTC_B1, DTC_B2, 0x01 };
static const uint8 rq190208[] = { 0x19, 0x02, 0x08 };
static const uint8 rq190601[] = { 0x19, 0x06, DTC_B0, DTC_B1, DTC_B2, 0x01 };
static const uint8 rq1101[]   = { 0x11, 0x01 };
static const uint8 rs1101[]   = { 0x51, 0x01 };
static uint16 st_timeReqBefore;

static boolean St_DtcHdr(const uint8 *r, uint8 sub)
{
    return ((r[0] == 0x59u) && (r[1] == sub) && (r[2] == DTC_B0) && (r[3] == DTC_B1) && (r[4] == DTC_B2)) ? TRUE : FALSE;
}
static boolean St_Inject(void)
{
    st_timeReqBefore = Tst_TimeSrv_GetRequestCount();
    return (Dem_SetEventStatus(DEM_EVT_CAN_BUSOFF, DEM_EVENT_STATUS_FAILED) == E_OK) ? TRUE : FALSE;
}
static boolean St_TimeRequested(void)
{
    return ((Tst_TimeSrv_GetRequestCount() > st_timeReqBefore) && (Dem_IsWaitingForTime() == FALSE)) ? TRUE : FALSE;
}
static boolean St_Chk1906Stored(const uint8 *r, uint16 len)
{
    return ((len == 18u) && St_DtcHdr(r, 0x06u) && ((r[5] & DEM_UDS_STATUS_CDTC) != 0u) &&
            (r[6] == 0x01u) && (r[7] == 1u) &&
            (r[8] == 0x10u) && (Lib_GetU32BE(&r[9])  == TST_TIMESRV_DEFAULT_TIME) &&
            (r[13] == 0x11u) && (Lib_GetU32BE(&r[14]) == TST_TIMESRV_DEFAULT_TIME)) ? TRUE : FALSE;
}
static boolean St_Chk1904(const uint8 *r, uint16 len)
{
    return ((len == 22u) && St_DtcHdr(r, 0x04u) && (r[6] == 0x01u) && (r[7] == 0x01u) &&
            (r[8] == 0x01u) && (r[9] == 0x00u)) ? TRUE : FALSE;
}
static boolean St_Chk190208(const uint8 *r, uint16 len)
{
    uint16 i;
    if ((len < 3u) || (r[0] != 0x59u) || (r[1] != 0x02u) || (((len - 3u) % 4u) != 0u)) { return FALSE; }
    for (i = 3u; i < len; i += 4u) {
        if ((r[i] == DTC_B0) && (r[i + 1u] == DTC_B1) && (r[i + 2u] == DTC_B2) &&
            ((r[i + 3u] & DEM_UDS_STATUS_CDTC) != 0u)) { return TRUE; }
    }
    return FALSE;
}
static boolean St_Chk1906Persist(const uint8 *r, uint16 len)
{
    return ((len == 8u) && St_DtcHdr(r, 0x06u) && ((r[5] & DEM_UDS_STATUS_CDTC) != 0u) &&
            (r[6] == 0x01u) && (r[7] == 1u)) ? TRUE : FALSE;
}
static boolean St_Chk1906Cleared(const uint8 *r, uint16 len)
{
    return ((len == 18u) && St_DtcHdr(r, 0x06u) && ((r[5] & DEM_UDS_STATUS_CDTC) == 0u) &&
            (r[7] == 0u) && (Lib_GetU32BE(&r[9]) == DEM_TIMESTAMP_INVALID) &&
            (Lib_GetU32BE(&r[14]) == DEM_TIMESTAMP_INVALID)) ? TRUE : FALSE;
}

#define S(w, f, rq, rs)   { (w), (f), (uint8)sizeof(rq), (rq), (uint8)sizeof(rs), (rs), NULL_PTR, NULL_PTR, NULL_PTR }
#define SN(w, f, rq)      { (w), (f), (uint8)sizeof(rq), (rq), 0u, NULL_PTR, NULL_PTR, NULL_PTR, NULL_PTR }
#define SC(w, rq, chk)    { (w), 0u, (uint8)sizeof(rq), (rq), 0u, NULL_PTR, NULL_PTR, NULL_PTR, (chk) }
#define SL(w, fn)         { (w), TST_F_LOCAL, 0u, NULL_PTR, 0u, NULL_PTR, NULL_PTR, (fn), NULL_PTR }

static const Tst_StepType St_Steps[] = {
    /*  1 */ S(300u, 0u, rq3E00,   rs3E00),
    /*  2 */ S(0u,   0u, rqF1A0,   rsF1A0),
    /*  3 */ S(0u,   0u, rqF189,   rsF189),
    /*  4 */ S(0u,   0u, rqF180,   rsF180),
    /*  5 */ S(0u,   0u, rq1003,   rs1003),
    /*  6 */ S(0u,   0u, rqMulti1, rsMulti1),
    /*  7 */ S(0u,   0u, rqMulti2, rsMulti2),
    /*  8 */ SN(0u,  TST_F_FUNC | TST_F_NO_RESP, rq3E80),
    /*  9 */ S(0u,   0u, rqBadDid, rsNrc2231),
    /* 10 */ S(0u,   0u, rqUnknown, rsNrc9911),
    /* 11 */ SN(0u,  TST_F_FUNC | TST_F_NO_RESP, rqUnknown),
    /* 12 */ S(0u,   0u, rq1001,   rs1001),
    /* 13 */ S(0u,   0u, rq1002,   rsNrc107E),
    /* 14 */ S(0u,   0u, rq1003,   rs1003),
    /* 15 */ { 0u, TST_F_EXPECT_RESET, (uint8)sizeof(rq1002), rq1002, (uint8)sizeof(rs1002), rs1002,
               St_StageBoot, NULL_PTR, NULL_PTR },
    /* 16 */ SL(300u, St_FlagCleared),
    /* 17 */ S(0u,   0u, rqF186,   rsF186_1),
    /* 18 */ S(0u,   0u, rqF1A0,   rsF1A0),
#if (ECU_NUM_BMP280 > 0u)
    /* 19 */ SC(500u, rq0101, St_Chk0101),
    /* 20 */ SC(0u,   rq0102, St_Chk0102),
    /* 21 */ SC(0u,   rq0103, St_Chk0103),
    /* 22 */ SL(600u, St_ComFrames),
#endif
#if (ECU_HAS_INA219 == 1u)
    /* 19 */ SC(500u, rq0201, St_Chk0201),
    /* 20 */ SL(600u, St_ComFrames),
#endif
    /* phase 5 */
    S(0u,   0u, rq14, rs14),
    SL(0u,  St_Inject),
    SL(400u, St_TimeRequested),
    SC(0u,  rq1906FF, St_Chk1906Stored),
    SC(0u,  rq190401, St_Chk1904),
    SC(0u,  rq190208, St_Chk190208),
    { 0u, TST_F_EXPECT_RESET, (uint8)sizeof(rq1101), rq1101, (uint8)sizeof(rs1101), rs1101,
      St_StageReset, NULL_PTR, NULL_PTR },
    SC(500u, rq190601, St_Chk1906Persist),
    S(0u,   0u, rq14, rs14),
    SC(0u,  rq1906FF, St_Chk1906Cleared),
};

typedef char St_IdxCheck[(sizeof(St_Steps) / sizeof(St_Steps[0]) == (P5_FIRST + 10u)) ? 1 : -1];

static boolean st_finished;

void App_SelfTest_Init(void)
{
    uint16 stage = Tst_Stage_Read();
    Tst_Stage_Write(STAGE_IDLE);                 /* pressing RESET later restarts the test */
    st_finished = FALSE;
    Tst_ComMon_Reset();
    Tst_Script_Start(St_Steps, (uint8)(sizeof(St_Steps) / sizeof(St_Steps[0])),
                     STAGE_IS_RESUME(stage) ? (uint8)(stage & 0xFFu) : 0u);
}

void App_SelfTest_MainFunction(void)
{
    Tst_Script_MainFunction();
    if ((st_finished == FALSE) && (Tst_Script_GetResult() != TST_RUNNING)) {
        st_finished = TRUE;
        Tst_Stage_Write(STAGE_IDLE);
    }
}

Tst_ResultType App_SelfTest_GetResult(void)     { return Tst_Script_GetResult(); }
uint8          App_SelfTest_GetFailedStep(void) { return Tst_Script_GetFailedStep(); }
