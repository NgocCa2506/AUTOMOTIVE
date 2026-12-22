/**
 * @file    Dcm_Dtc.c
 */
#include "Dcm_Dtc.h"
#include "Dem.h"
#include "Lib.h"

static uint16 Dcm_PutDtcStatus(uint8 *p, uint32 dtc, const Dem_EventRecordType *r)
{
    Lib_PutU24BE(p, dtc);
    p[3] = (uint8)(r->status & DEM_STATUS_AVAILABILITY_MASK);
    return 4u;
}

static Std_ReturnType Dcm_ReportByMask(const Dcm_MsgContextType *in, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    uint8 *rs = msg->resData;
    uint8 sub = in->reqData[0];
    uint8 mask, i;
    uint16 out, cnt = 0u;
    uint32 dtc;
    Dem_EventRecordType r;

    if (in->reqDataLen != 2u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }
    mask = in->reqData[1];
    rs[0] = sub;
    rs[1] = DEM_STATUS_AVAILABILITY_MASK;
    out = 2u;
    for (i = 0u; i < Dem_GetNumberOfEvents(); i++) {
        (void)Dem_GetEventRecord(i, &dtc, &r);
        if ((r.status & mask & DEM_STATUS_AVAILABILITY_MASK) != 0u) {
            cnt++;
            if (sub == 0x02u) { out = (uint16)(out + Dcm_PutDtcStatus(&rs[out], dtc, &r)); }
        }
    }
    if (sub == 0x01u) {
        rs[2] = DCM_DTC_FORMAT_ISO14229;
        Lib_PutU16BE(&rs[3], cnt);
        out = 5u;
    }
    msg->resDataLen = out;
    return E_OK;
}

static Std_ReturnType Dcm_ReportByDtc(const Dcm_MsgContextType *in, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    uint8 *rs = msg->resData;
    uint8 sub = in->reqData[0];
    uint8 rec;
    sint16 idx;
    uint16 out;
    uint32 dtc;
    Dem_EventRecordType r;

    if (in->reqDataLen != 5u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }
    idx = Dem_FindDtc(Lib_GetU24BE(&in->reqData[1]));
    rec = in->reqData[4];
    if (idx < 0) { *nrc = DCM_E_REQUESTOUTOFRANGE; return E_NOT_OK; }
    (void)Dem_GetEventRecord((uint8)idx, &dtc, &r);

    rs[0] = sub;
    out = (uint16)(1u + Dcm_PutDtcStatus(&rs[1], dtc, &r));
    if (sub == 0x04u) {
        if ((rec != 0x01u) && (rec != 0xFFu)) { *nrc = DCM_E_REQUESTOUTOFRANGE; return E_NOT_OK; }
        if (r.ffValid == 1u) {
            rs[out++] = 0x01u;                                   /* snapshot record number */
            rs[out++] = 0x01u;                                   /* number of identifiers  */
            Lib_PutU16BE(&rs[out], DCM_DTC_SNAPSHOT_DID); out += 2u;
            Lib_MemCopy(&rs[out], r.ff, DEM_FF_SIZE);    out += DEM_FF_SIZE;
        }
    } else {
        if ((rec != 0x01u) && (rec != 0x10u) && (rec != 0x11u) && (rec != 0xFFu)) {
            *nrc = DCM_E_REQUESTOUTOFRANGE; return E_NOT_OK;
        }
        if ((rec == 0x01u) || (rec == 0xFFu)) { rs[out++] = 0x01u; rs[out++] = r.occurrence; }
        if ((rec == 0x10u) || (rec == 0xFFu)) { rs[out++] = 0x10u; Lib_PutU32BE(&rs[out], r.firstTs); out += 4u; }
        if ((rec == 0x11u) || (rec == 0xFFu)) { rs[out++] = 0x11u; Lib_PutU32BE(&rs[out], r.lastTs);  out += 4u; }
    }
    msg->resDataLen = out;
    return E_OK;
}

Std_ReturnType Dcm_SvcReadDtcInfo(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    (void)op;
    switch (msg->reqData[0]) {
    case 0x01u:
    case 0x02u:
        return Dcm_ReportByMask(msg, msg, nrc);
    case 0x04u:
    case 0x06u:
        return Dcm_ReportByDtc(msg, msg, nrc);
    default:
        *nrc = DCM_E_SUBFUNCTIONNOTSUPPORTED;
        return E_NOT_OK;
    }
}

Std_ReturnType Dcm_SvcClearDtc(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc)
{
    if (msg->reqDataLen != 3u) { *nrc = DCM_E_INCORRECTMESSAGELENGTHORINVALIDFORMAT; return E_NOT_OK; }
    if (Lib_GetU24BE(msg->reqData) != 0xFFFFFFu) { *nrc = DCM_E_REQUESTOUTOFRANGE; return E_NOT_OK; }
    if (op == DCM_INITIAL) { return DCM_E_PENDING; }          /* 7F 14 78 first: erase stalls the CPU */
    if (Dem_ClearAllDTC() != E_OK) { *nrc = DCM_E_GENERALPROGRAMMINGFAILURE; return E_NOT_OK; }
    msg->resDataLen = 0u;
    return E_OK;
}
