/**
 * @file    Dcm_Dtc.h
 * @brief   UDS 0x19 ReadDTCInformation and 0x14 ClearDiagnosticInformation (Dcm DSP part).
 *
 *  19 01 mask         -> 59 01 7F 01 count(2)
 *  19 02 mask         -> 59 02 7F {DTC(3) status}*
 *  19 04 DTC(3) rec   -> 59 04 DTC(3) status [01 01 01 00 FF(12)]          rec = 01 / FF
 *  19 06 DTC(3) rec   -> 59 06 DTC(3) status {recNo data}                   rec = 01 / 10 / 11 / FF
 *        extended data 0x01 occurrence counter (1 B)
 *        extended data 0x10 first failure unix time (4 B, FFFFFFFF = unknown)
 *        extended data 0x11 last  failure unix time (4 B)
 *  14 FF FF FF        -> (7F 14 78) 54          group "all DTCs" only
 */
#ifndef DCM_DTC_H
#define DCM_DTC_H

#include "Dcm.h"

#define DCM_DTC_SNAPSHOT_DID      0x0100u
#define DCM_DTC_FORMAT_ISO14229   0x01u

Std_ReturnType Dcm_SvcReadDtcInfo(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);
Std_ReturnType Dcm_SvcClearDtc(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);

#endif /* DCM_DTC_H */
