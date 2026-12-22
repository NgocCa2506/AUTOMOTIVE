/**
 * @file    PduR_Dcm.h
 * @brief   PduR API used by Dcm.
 */
#ifndef PDUR_DCM_H
#define PDUR_DCM_H

#include "ComStack_Types.h"

#define PDUR_DCM_TX_DIAG   0u

Std_ReturnType PduR_DcmTransmit(PduIdType txPduId, const PduInfoType *info);

#endif /* PDUR_DCM_H */
