/**
 * @file    Ota_Tester.c
 * @brief   [TEST ONLY] OTA sequence = 80_CAN_UDS_CONTRACT.md section 7.
 *          Round 1 is interrupted on purpose (tester "disappears" after a few blocks),
 *          round 2 completes. Steps (number = LED blink count on failure):
 *
 *   1  22 F1A0                 -> read mode (0 App / 1 Boot)
 *   2  10 03                   (only if App)
 *   3  10 02                   (only if App) -> 50 02, wait 1 s
 *   4  22 F1A0                 -> mode 1 (Bootloader)
 *   5  10 02                   -> 50 02
 *   6  31 01 FF00              -> 71 01 FF 00 00   (NRC 78 allowed)
 *   7  34 00 44 08004400 size  -> 74 20 01 02
 *   8  36 xx ...               -> 76 xx            (round 1: stop after 8 blocks)
 *   9  [round 1] wait 6 s, 22 F1A0 -> still Bootloader (mode 1)
 *  10  [round 1] 22 F189       -> FF FF FF (header erased)   -> back to step 5
 *  11  37                      -> 77
 *  12  31 01 FF01              -> 71 01 FF 01 00
 *  13  11 01                   -> 51 01, wait 1.5 s
 *  14  22 F1A0                 -> mode 0 (new App running)
 *  15  22 F189                 -> version of the embedded image
 */
#include "Ota_Tester.h"
#include "Tst_Uds.h"
#include "Gpt.h"
#include "Lib.h"
#include "Ecu_Cfg.h"

#define BLOCK_DATA    256u
#define ROUND1_BLOCKS 8u

typedef enum { PH_SEND = 0, PH_WAIT, PH_DELAY, PH_DONE } Ota_PhaseType;

static Ota_PhaseType  ph;
static uint8          step;           /* 1..15 */
static uint8          round;
static uint32         tDelay, delayMs;
static uint32         off;
static uint8          bsc;
static uint8          blocksSent;
static Tst_ResultType result;
static uint8          failedStep;
static uint8          req[BLOCK_DATA + 2u];

static void Ota_Fail(void) { result = TST_FAILED; failedStep = step; ph = PH_DONE; }

static void Ota_Goto(uint8 s, uint32 delay)
{
    step = s;
    delayMs = delay;
    tDelay = Gpt_GetTickMs();
    ph = (delay != 0u) ? PH_DELAY : PH_SEND;
}

static boolean Ota_Resp(const uint8 *exp, uint16 expLen)
{
    uint16 len;
    const uint8 *r = Tst_Uds_GetResponse(&len);
    return ((len == expLen) && (Lib_MemCompare(r, exp, expLen) == 0)) ? TRUE : FALSE;
}

void Ota_Tester_Init(void)
{
    result = TST_RUNNING;
    failedStep = 0u;
    round = 1u;
    Ota_Goto(1u, 500u);
}

Tst_ResultType Ota_Tester_GetResult(void)     { return result; }
uint8          Ota_Tester_GetFailedStep(void) { return failedStep; }

static void Ota_Send(void)
{
    uint16 len = 0u;
    uint32 timeout = 300u;

    switch (step) {
    case 1: case 4: case 9: case 14:
        req[0] = 0x22u; req[1] = 0xF1u; req[2] = 0xA0u; len = 3u; break;
    case 10: case 15:
        req[0] = 0x22u; req[1] = 0xF1u; req[2] = 0x89u; len = 3u; break;
    case 2:
        req[0] = 0x10u; req[1] = 0x03u; len = 2u; break;
    case 3: case 5:
        req[0] = 0x10u; req[1] = 0x02u; len = 2u; break;
    case 6:
        req[0] = 0x31u; req[1] = 0x01u; req[2] = 0xFFu; req[3] = 0x00u; len = 4u; timeout = 1000u; break;
    case 7:
        req[0] = 0x34u; req[1] = 0x00u; req[2] = 0x44u;
        Lib_PutU32BE(&req[3], 0x08004400u);
        Lib_PutU32BE(&req[7], Tst_OtaImageLen);
        len = 11u; break;
    case 8: {
        uint32 n = Tst_OtaImageLen - off;
        if (n > BLOCK_DATA) { n = BLOCK_DATA; }
        req[0] = 0x36u; req[1] = bsc;
        Lib_MemCopy(&req[2], &Tst_OtaImage[off], n);
        len = (uint16)(n + 2u); break;
    }
    case 11:
        req[0] = 0x37u; len = 1u; break;
    case 12:
        req[0] = 0x31u; req[1] = 0x01u; req[2] = 0xFFu; req[3] = 0x01u; len = 4u; timeout = 1000u; break;
    case 13:
        req[0] = 0x11u; req[1] = 0x01u; len = 2u; break;
    default:
        Ota_Fail(); return;
    }
    if (Tst_Uds_Request(req, len, FALSE, timeout) != E_OK) { Ota_Fail(); return; }
    ph = PH_WAIT;
}

static void Ota_Evaluate(void)
{
    static const uint8 rs1003[] = { 0x50, 0x03, 0x00, 0x32, 0x01, 0xF4 };
    static const uint8 rs1002[] = { 0x50, 0x02, 0x00, 0x32, 0x01, 0xF4 };
    static const uint8 rsBoot[] = { 0x62, 0xF1, 0xA0, (uint8)TST_TARGET, 0x01 };
    static const uint8 rsApp[]  = { 0x62, 0xF1, 0xA0, (uint8)TST_TARGET, 0x00 };
    static const uint8 rsNoVer[] = { 0x62, 0xF1, 0x89, 0xFF, 0xFF, 0xFF };
    static const uint8 rsErase[] = { 0x71, 0x01, 0xFF, 0x00, 0x00 };
    static const uint8 rsDl[]    = { 0x74, 0x20, 0x01, 0x02 };
    static const uint8 rsExit[]  = { 0x77 };
    static const uint8 rsCheck[] = { 0x71, 0x01, 0xFF, 0x01, 0x00 };
    static const uint8 rsReset[] = { 0x51, 0x01 };
    uint8 rsVer[6];
    uint8 rsTd[2];

    if (Tst_Uds_GetStatus() != TST_UDS_DONE) { Ota_Fail(); return; }

    switch (step) {
    case 1:
        if (Ota_Resp(rsApp, sizeof(rsApp)) == TRUE)       { Ota_Goto(2u, 0u); }
        else if (Ota_Resp(rsBoot, sizeof(rsBoot)) == TRUE) { Ota_Goto(5u, 0u); }
        else { Ota_Fail(); }
        break;
    case 2:  if (Ota_Resp(rs1003, sizeof(rs1003)) == TRUE) { Ota_Goto(3u, 0u); } else { Ota_Fail(); } break;
    case 3:  if (Ota_Resp(rs1002, sizeof(rs1002)) == TRUE) { Ota_Goto(4u, 1000u); } else { Ota_Fail(); } break;
    case 4:  if (Ota_Resp(rsBoot, sizeof(rsBoot)) == TRUE) { Ota_Goto(6u, 0u); } else { Ota_Fail(); } break;  /* already Programming */
    case 5:  if (Ota_Resp(rs1002, sizeof(rs1002)) == TRUE) { Ota_Goto(6u, 0u); } else { Ota_Fail(); } break;
    case 6:  if (Ota_Resp(rsErase, sizeof(rsErase)) == TRUE) { Ota_Goto(7u, 0u); } else { Ota_Fail(); } break;
    case 7:
        if (Ota_Resp(rsDl, sizeof(rsDl)) == TRUE) { off = 0u; bsc = 1u; blocksSent = 0u; Ota_Goto(8u, 0u); }
        else { Ota_Fail(); }
        break;
    case 8:
        rsTd[0] = 0x76u; rsTd[1] = bsc;
        if (Ota_Resp(rsTd, 2u) == FALSE) { Ota_Fail(); break; }
        off += ((Tst_OtaImageLen - off) > BLOCK_DATA) ? BLOCK_DATA : (Tst_OtaImageLen - off);
        bsc++;
        blocksSent++;
        if ((round == 1u) && (blocksSent >= ROUND1_BLOCKS)) { Ota_Goto(9u, 6000u); }   /* "tester lost" */
        else if (off >= Tst_OtaImageLen)                   { Ota_Goto(11u, 0u); }
        else                                               { Ota_Goto(8u, 0u); }
        break;
    case 9:  if (Ota_Resp(rsBoot, sizeof(rsBoot)) == TRUE) { Ota_Goto(10u, 0u); } else { Ota_Fail(); } break;
    case 10:
        if (Ota_Resp(rsNoVer, sizeof(rsNoVer)) == TRUE) { round = 2u; Ota_Goto(5u, 0u); } else { Ota_Fail(); }
        break;
    case 11: if (Ota_Resp(rsExit, sizeof(rsExit)) == TRUE) { Ota_Goto(12u, 0u); } else { Ota_Fail(); } break;
    case 12: if (Ota_Resp(rsCheck, sizeof(rsCheck)) == TRUE) { Ota_Goto(13u, 0u); } else { Ota_Fail(); } break;
    case 13: if (Ota_Resp(rsReset, sizeof(rsReset)) == TRUE) { Ota_Goto(14u, 1500u); } else { Ota_Fail(); } break;
    case 14: if (Ota_Resp(rsApp, sizeof(rsApp)) == TRUE) { Ota_Goto(15u, 0u); } else { Ota_Fail(); } break;
    case 15:
        /* swVersion is little-endian at header offset 8: [8]=patch [9]=minor [10]=major */
        rsVer[0] = 0x62u; rsVer[1] = 0xF1u; rsVer[2] = 0x89u;
        rsVer[3] = Tst_OtaImage[10]; rsVer[4] = Tst_OtaImage[9]; rsVer[5] = Tst_OtaImage[8];
        if (Ota_Resp(rsVer, 6u) == TRUE) { result = TST_PASSED; ph = PH_DONE; } else { Ota_Fail(); }
        break;
    default:
        Ota_Fail();
        break;
    }
}

void Ota_Tester_MainFunction(void)
{
    switch (ph) {
    case PH_DELAY:
        if (Lib_Elapsed(Gpt_GetTickMs(), tDelay) >= delayMs) { ph = PH_SEND; }
        break;
    case PH_SEND:
        Ota_Send();
        break;
    case PH_WAIT:
        if (Tst_Uds_GetStatus() != TST_UDS_BUSY) { Ota_Evaluate(); }
        break;
    default:
        break;
    }
}
