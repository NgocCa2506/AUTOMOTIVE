/**
 * @file    Tst_Script.c
 * @brief   [TEST ONLY]
 */
#include "Tst_Script.h"
#include "Tst_Uds.h"
#include "Gpt.h"
#include "Lib.h"

typedef enum { SC_WAIT = 0, SC_SEND, SC_RUN, SC_WAIT_RESET, SC_DONE } Tst_ScStateType;

static const Tst_StepType *sc_steps;
static uint8  sc_num, sc_idx, sc_failed;
static Tst_ScStateType sc_state;
static Tst_ResultType  sc_result = TST_RUNNING;
static uint32 sc_t;

static void Tst_Script_Next(boolean ok)
{
    if (ok == FALSE) {
        sc_result = TST_FAILED;
        sc_failed = (uint8)(sc_idx + 1u);
        sc_state  = SC_DONE;
        return;
    }
    sc_idx++;
    if (sc_idx >= sc_num) { sc_result = TST_PASSED; sc_state = SC_DONE; return; }
    sc_state = SC_WAIT;
    sc_t = Gpt_GetTickMs();
}

void Tst_Script_Start(const Tst_StepType *steps, uint8 numSteps, uint8 firstStep)
{
    sc_steps  = steps;
    sc_num    = numSteps;
    sc_idx    = firstStep;
    sc_failed = 0u;
    sc_result = TST_RUNNING;
    sc_state  = SC_WAIT;
    sc_t      = Gpt_GetTickMs();
}

Tst_ResultType Tst_Script_GetResult(void)     { return sc_result; }
uint8          Tst_Script_GetFailedStep(void) { return sc_failed; }

void Tst_Script_MainFunction(void)
{
    const Tst_StepType *s;
    uint32 now = Gpt_GetTickMs();

    if ((sc_state == SC_DONE) || (sc_steps == NULL_PTR)) { return; }
    s = &sc_steps[sc_idx];

    switch (sc_state) {
    case SC_WAIT:
        if (Lib_Elapsed(now, sc_t) >= s->waitMs) { sc_state = SC_SEND; }
        break;

    case SC_SEND:
        if (s->before != NULL_PTR) { s->before(); }
        if ((s->flags & TST_F_LOCAL) != 0u) {
            Tst_Script_Next((s->local != NULL_PTR) ? s->local() : FALSE);
            break;
        }
        if (Tst_Uds_Request(s->req, s->reqLen, ((s->flags & TST_F_FUNC) != 0u) ? TRUE : FALSE,
                            ((s->flags & TST_F_NO_RESP) != 0u) ? 300u : 200u) != E_OK) {
            Tst_Script_Next(FALSE);
        } else {
            sc_state = SC_RUN;
        }
        break;

    case SC_RUN: {
        Tst_UdsStatusType us = Tst_Uds_GetStatus();
        if (us == TST_UDS_BUSY) { break; }
        if ((s->flags & TST_F_NO_RESP) != 0u) {
            Tst_Script_Next((us == TST_UDS_TIMEOUT) ? TRUE : FALSE);
        } else if (us == TST_UDS_DONE) {
            uint16 len;
            const uint8 *r = Tst_Uds_GetResponse(&len);
            boolean ok;
            if (s->check != NULL_PTR) {
                ok = s->check(r, len);
            } else {
                ok = ((len == s->resLen) && (Lib_MemCompare(r, s->res, len) == 0)) ? TRUE : FALSE;
            }
            if ((ok == TRUE) && ((s->flags & TST_F_EXPECT_RESET) != 0u)) {
                sc_state = SC_WAIT_RESET;
                sc_t = now;
            } else {
                Tst_Script_Next(ok);
            }
        } else {
            Tst_Script_Next(FALSE);
        }
        break;
    }

    case SC_WAIT_RESET:
        if (Lib_Elapsed(now, sc_t) > 1500u) { Tst_Script_Next(FALSE); }   /* no reset happened */
        break;

    default:
        break;
    }
}
