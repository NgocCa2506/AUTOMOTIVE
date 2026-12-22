/**
 * @file    Tst_Script.h
 * @brief   [TEST ONLY] Table driven UDS test runner on top of Tst_Uds.
 */
#ifndef TST_SCRIPT_H
#define TST_SCRIPT_H

#include "Std_Types.h"
#include "Tst_Led.h"

#define TST_F_FUNC          0x01u   /* send on functional ID 0x7DF                    */
#define TST_F_NO_RESP       0x02u   /* expect no response (timeout 300 ms)            */
#define TST_F_EXPECT_RESET  0x04u   /* after the response the running MCU must reset  */
#define TST_F_LOCAL         0x08u   /* no request: call 'local' check only            */

typedef struct {
    uint16       waitMs;            /* idle time before the step                      */
    uint8        flags;
    uint8        reqLen;
    const uint8 *req;
    uint8        resLen;
    const uint8 *res;               /* exact expected response (if check == NULL)     */
    void       (*before)(void);     /* optional, called right before sending          */
    boolean    (*local)(void);      /* TST_F_LOCAL check                              */
    boolean    (*check)(const uint8 *res, uint16 len);   /* custom response check     */
} Tst_StepType;

void           Tst_Script_Start(const Tst_StepType *steps, uint8 numSteps, uint8 firstStep);
void           Tst_Script_MainFunction(void);     /* every 1 ms, after Tst_Uds_MainFunction */
Tst_ResultType Tst_Script_GetResult(void);
uint8          Tst_Script_GetFailedStep(void);    /* 1-based */

#endif /* TST_SCRIPT_H */
