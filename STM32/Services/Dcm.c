/**
 * @file    Dcm.c
 * @brief   Dcm core: request dispatch, NRC handling, 0x78 response pending,
 *          S3 session timeout, post-response reset, functional NRC suppression.
 */
#include "Dcm.h"
#include "PduR_Dcm.h"
#include "Gpt.h"
#include "Lib.h"

#define DCM_RCRRP_PERIOD_MS   2000u   /* re-send 0x78 well before P2* (5 s) */

typedef enum {
    DCM_ST_IDLE = 0,
    DCM_ST_NEW_REQ,
    DCM_ST_PENDING,
    DCM_ST_WAIT_RCRRP_CONF,
    DCM_ST_SEND_FINAL,
    DCM_ST_WAIT_FINAL_CONF
} Dcm_StateType;

static uint8   dcm_reqBuf[DCM_BUF_SIZE];
static uint16  dcm_reqLen;
static boolean dcm_reqFunctional;
static uint8   dcm_resBuf[DCM_BUF_SIZE];
static uint16  dcm_resLen;
static uint8   dcm_rcrrpBuf[3];

static Dcm_StateType               dcm_state;
static const Dcm_ServiceCfgType   *dcm_svc;
static Dcm_MsgContextType          dcm_msg;
static boolean                     dcm_suppressPos;
static uint8                       dcm_session;
static uint32                      dcm_s3Timer;
static uint32                      dcm_rcrrpTimer;
static uint32                      dcm_resetTimer;
static boolean                     dcm_resetRequested;
static boolean                     dcm_resetArmed;

/* --------------------------------------------------------------- helpers */
static Std_ReturnType Dcm_Send(uint8 *data, uint16 len)
{
    PduInfoType info;
    info.SduDataPtr = data;
    info.SduLength  = len;
    return PduR_DcmTransmit(PDUR_DCM_TX_DIAG, &info);
}

static boolean Dcm_IsSuppressedNrcForFunctional(uint8 nrc)
{
    return ((nrc == DCM_E_SERVICENOTSUPPORTED) || (nrc == DCM_E_SUBFUNCTIONNOTSUPPORTED) ||
            (nrc == DCM_E_REQUESTOUTOFRANGE) ||
            (nrc == DCM_E_SUBFUNCTIONNOTSUPPORTEDINACTIVESESSION) ||
            (nrc == DCM_E_SERVICENOTSUPPORTEDINACTIVESESSION)) ? TRUE : FALSE;
}

static void Dcm_FinishWithoutResponse(void)
{
    dcm_state = DCM_ST_IDLE;
    dcm_s3Timer = Gpt_GetTickMs();
    if (dcm_resetRequested == TRUE) {
        dcm_resetArmed = TRUE;
        dcm_resetTimer = Gpt_GetTickMs();
    }
}

static void Dcm_PrepareNrc(uint8 sid, uint8 nrc)
{
    if ((dcm_reqFunctional == TRUE) && (Dcm_IsSuppressedNrcForFunctional(nrc) == TRUE)) {
        dcm_resLen = 0u;
    } else {
        dcm_resBuf[0] = 0x7Fu;
        dcm_resBuf[1] = sid;
        dcm_resBuf[2] = nrc;
        dcm_resLen = 3u;
    }
    dcm_resetRequested = FALSE;   /* never reset after a negative response */
}

static void Dcm_HandleResult(Std_ReturnType ret, uint8 nrc)
{
    uint8 sid = dcm_reqBuf[0];

    if (ret == DCM_E_PENDING) {
        if ((dcm_state != DCM_ST_PENDING) || (Lib_Elapsed(Gpt_GetTickMs(), dcm_rcrrpTimer) >= DCM_RCRRP_PERIOD_MS)) {
            dcm_rcrrpBuf[0] = 0x7Fu;
            dcm_rcrrpBuf[1] = sid;
            dcm_rcrrpBuf[2] = DCM_E_RESPONSEPENDING;
            if (Dcm_Send(dcm_rcrrpBuf, 3u) == E_OK) {
                dcm_rcrrpTimer = Gpt_GetTickMs();
                dcm_state = DCM_ST_WAIT_RCRRP_CONF;
                return;
            }
        }
        dcm_state = DCM_ST_PENDING;
        return;
    }

    if (ret == E_OK) {
        if (dcm_suppressPos == TRUE) {
            dcm_resLen = 0u;
        } else {
            dcm_resBuf[0] = (uint8)(sid + 0x40u);
            dcm_resLen = (uint16)(1u + dcm_msg.resDataLen);
        }
    } else {
        Dcm_PrepareNrc(sid, nrc);
    }

    if (dcm_resLen == 0u) {
        Dcm_FinishWithoutResponse();
    } else {
        dcm_state = DCM_ST_SEND_FINAL;
    }
}

static void Dcm_ProcessNewRequest(void)
{
    uint8 sid = dcm_reqBuf[0];
    uint8 i;
    Dcm_NegativeResponseCodeType nrc = DCM_E_GENERALREJECT;
    Std_ReturnType ret;

    dcm_svc = NULL_PTR;
    dcm_suppressPos = FALSE;
    dcm_resetRequested = FALSE;

    for (i = 0u; i < Dcm_NumServices; i++) {
        if (Dcm_ServiceCfg[i].sid == sid) { dcm_svc = &Dcm_ServiceCfg[i]; break; }
    }
    if (dcm_svc == NULL_PTR) {
        Dcm_HandleResult(E_NOT_OK, DCM_E_SERVICENOTSUPPORTED);
        return;
    }
    if ((dcm_svc->sessionMask & DCM_SES_MASK(dcm_session)) == 0u) {
        Dcm_HandleResult(E_NOT_OK, DCM_E_SERVICENOTSUPPORTEDINACTIVESESSION);
        return;
    }
    if (dcm_svc->hasSubFunction == TRUE) {
        if (dcm_reqLen < 2u) {
            Dcm_HandleResult(E_NOT_OK, DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT);
            return;
        }
        if ((dcm_reqBuf[1] & 0x80u) != 0u) {
            dcm_suppressPos = TRUE;
            dcm_reqBuf[1] &= 0x7Fu;
        }
    }

    dcm_msg.reqData       = &dcm_reqBuf[1];
    dcm_msg.reqDataLen    = (uint16)(dcm_reqLen - 1u);
    dcm_msg.resData       = &dcm_resBuf[1];
    dcm_msg.resDataLen    = 0u;
    dcm_msg.resMaxDataLen = (uint16)(DCM_BUF_SIZE - 1u);
    dcm_msg.isFunctional  = dcm_reqFunctional;

    ret = dcm_svc->fnc(DCM_INITIAL, &dcm_msg, &nrc);
    Dcm_HandleResult(ret, nrc);
}

/* ------------------------------------------------------------------ API */
void Dcm_Init(uint8 startSession)
{
    dcm_state = DCM_ST_IDLE;
    dcm_session = startSession;
    dcm_s3Timer = Gpt_GetTickMs();
    dcm_resetRequested = FALSE;
    dcm_resetArmed = FALSE;
}

uint8 Dcm_GetActiveSession(void) { return dcm_session; }

void Dcm_RequestResetAfterResponse(void) { dcm_resetRequested = TRUE; }

void Dcm_RxIndication(PduIdType rxPduId, const PduInfoType *info)
{
    const uint8 *data = info->SduDataPtr;
    PduLengthType len = info->SduLength;
    boolean isFunctional = (rxPduId == DCM_RX_FUNC) ? TRUE : FALSE;
    if ((len == 0u) || (len > DCM_BUF_SIZE)) { return; }

    /* A new request proves the tester got our last response even if the
     * TX confirmation has not been processed yet (same 1 ms slot). */
    if (dcm_state == DCM_ST_WAIT_FINAL_CONF) { Dcm_FinishWithoutResponse(); }

    if (dcm_state != DCM_ST_IDLE) {
        /* Busy: only keep the session alive on TesterPresent, drop the rest */
        if ((len == 2u) && (data[0] == 0x3Eu)) { dcm_s3Timer = Gpt_GetTickMs(); }
        return;
    }
    Lib_MemCopy(dcm_reqBuf, data, len);
    dcm_reqLen = len;
    dcm_reqFunctional = isFunctional;
    dcm_state = DCM_ST_NEW_REQ;
}

void Dcm_TxConfirmation(PduIdType txPduId, Std_ReturnType result)
{
    (void)txPduId;
    (void)result;
    if (dcm_state == DCM_ST_WAIT_RCRRP_CONF) {
        dcm_state = DCM_ST_PENDING;
        return;
    }
    if (dcm_state == DCM_ST_WAIT_FINAL_CONF) {
        Dcm_FinishWithoutResponse();
    }
}

void Dcm_MainFunction(void)
{
    uint32 now = Gpt_GetTickMs();
    Dcm_NegativeResponseCodeType nrc = DCM_E_GENERALREJECT;

    switch (dcm_state) {
    case DCM_ST_NEW_REQ:
        Dcm_ProcessNewRequest();
        break;
    case DCM_ST_PENDING: {
        Std_ReturnType ret = dcm_svc->fnc(DCM_PENDING, &dcm_msg, &nrc);
        Dcm_HandleResult(ret, nrc);
        break;
    }
    case DCM_ST_WAIT_RCRRP_CONF:
        if (Lib_Elapsed(now, dcm_rcrrpTimer) > 1000u) { dcm_state = DCM_ST_PENDING; }   /* lost conf */
        break;
    default:
        break;
    }

    if (dcm_state == DCM_ST_SEND_FINAL) {
        if (Dcm_Send(dcm_resBuf, dcm_resLen) == E_OK) {
            dcm_state = DCM_ST_WAIT_FINAL_CONF;
            dcm_rcrrpTimer = now;
        }
    } else if (dcm_state == DCM_ST_WAIT_FINAL_CONF) {
        if (Lib_Elapsed(now, dcm_rcrrpTimer) > 2000u) { Dcm_FinishWithoutResponse(); }   /* lost conf */
    } else {
        /* nothing */
    }

    /* Post-response reset (after TX confirmation) */
    if ((dcm_resetArmed == TRUE) && (dcm_state == DCM_ST_IDLE)) {
        if (Lib_Elapsed(now, dcm_resetTimer) >= 5u) {   /* let the frame leave the bus */
            dcm_resetArmed = FALSE;
            DcmCallout_PerformReset();
        }
    }

    /* S3 server timeout */
    if ((dcm_state == DCM_ST_IDLE) && (dcm_session != DCM_DEFAULT_SESSION) &&
        (Lib_Elapsed(now, dcm_s3Timer) > DCM_S3_SERVER_MS)) {
        uint8 old = dcm_session;
        dcm_session = DCM_DEFAULT_SESSION;
        DcmCallout_S3Timeout(old);
    }
}

/* ======================================================= Core services */

/* 0x10 DiagnosticSessionControl */
Std_ReturnType Dcm_SvcSessionControl(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    uint8 ses;
    Std_ReturnType ret;
    (void)op;

    if (msg->reqDataLen != 1u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }
    ses = msg->reqData[0];
    if ((ses < DCM_DEFAULT_SESSION) || (ses > DCM_EXTENDED_SESSION)) {
        *nrc = DCM_E_SUBFUNCTIONNOTSUPPORTED;
        return E_NOT_OK;
    }
    ret = DcmCallout_SessionChange(dcm_session, ses, nrc);
    if (ret != E_OK) { return ret; }

    dcm_session = ses;
    msg->resData[0] = ses;
    Lib_PutU16BE(&msg->resData[1], DCM_P2_SERVER_MS);
    Lib_PutU16BE(&msg->resData[3], (uint16)(DCM_P2STAR_SERVER_MS / 10u));
    msg->resDataLen = 5u;
    return E_OK;
}

/* 0x11 ECUReset (01 hardReset, 03 softReset -> both a full MCU reset) */
Std_ReturnType Dcm_SvcEcuReset(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    (void)op;
    if (msg->reqDataLen != 1u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }
    if ((msg->reqData[0] != 0x01u) && (msg->reqData[0] != 0x03u)) {
        *nrc = DCM_E_SUBFUNCTIONNOTSUPPORTED;
        return E_NOT_OK;
    }
    msg->resData[0] = msg->reqData[0];
    msg->resDataLen = 1u;
    Dcm_RequestResetAfterResponse();
    return E_OK;
}

/* 0x3E TesterPresent */
Std_ReturnType Dcm_SvcTesterPresent(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    (void)op;
    if (msg->reqDataLen != 1u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }
    if (msg->reqData[0] != 0x00u) { *nrc = DCM_E_SUBFUNCTIONNOTSUPPORTED; return E_NOT_OK; }
    msg->resData[0] = 0x00u;
    msg->resDataLen = 1u;
    return E_OK;
}

/* 0x22 ReadDataByIdentifier (multiple DIDs supported) */
Std_ReturnType Dcm_SvcReadDid(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    uint16 i, out = 0u;
    uint8 k;
    boolean anyFound = FALSE;
    (void)op;

    if ((msg->reqDataLen == 0u) || ((msg->reqDataLen & 1u) != 0u)) {
        *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT;
        return E_NOT_OK;
    }
    for (i = 0u; i < msg->reqDataLen; i += 2u) {
        uint16 did = Lib_GetU16BE(&msg->reqData[i]);
        for (k = 0u; k < Dcm_NumDids; k++) {
            if (Dcm_DidCfg[k].did == did) {
                if ((uint16)(out + 2u + Dcm_DidCfg[k].len) > msg->resMaxDataLen) {
                    *nrc = DCM_E_RESPONSETOOLONG;
                    return E_NOT_OK;
                }
                Lib_PutU16BE(&msg->resData[out], did);
                if (Dcm_DidCfg[k].read(&msg->resData[out + 2u]) != E_OK) {
                    *nrc = DCM_E_CONDITIONSNOTCORRECT;
                    return E_NOT_OK;
                }
                out = (uint16)(out + 2u + Dcm_DidCfg[k].len);
                anyFound = TRUE;
                break;
            }
        }
    }
    if (anyFound == FALSE) { *nrc = DCM_E_REQUESTOUTOFRANGE; return E_NOT_OK; }
    msg->resDataLen = out;
    return E_OK;
}
