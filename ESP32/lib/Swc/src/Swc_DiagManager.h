/**
 * @file    Swc_DiagManager.h
 * @brief   SWC: DTC read / clear and ECU identification for the IVI, through the
 *          diagnostic tester CDD (one UDS session at a time; busy during an OTA).
 */
#ifndef SWC_DIAGMANAGER_H
#define SWC_DIAGMANAGER_H

#include "Rte_Types.h"

void    Swc_DiagManager_Init(void);
sint32  Swc_DiagManager_ReadDtcs(uint8 ecu, Rte_DtcType *out, uint8 max);
sint32  Swc_DiagManager_ClearDtcs(uint8 ecu);
boolean Swc_DiagManager_ReadInfo(uint8 ecu, Rte_EcuInfoType *info);

#endif
