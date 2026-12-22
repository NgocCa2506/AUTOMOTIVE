/**
 * @file    CanIf_Cfg.cpp
 */
#include "CanIf.h"
#include "Com.h"
#include "TimeSync.h"
#include "Cdd_DiagTester_Cbk.h"

const CanIf_RxPduCfgType CanIf_RxPduCfg[] = {
    { 0x7E8u, 1u,                     Cdd_DiagTester_RxIndication },
    { 0x7E9u, 2u,                     Cdd_DiagTester_RxIndication },
    { 0x7EAu, 3u,                     Cdd_DiagTester_RxIndication },
    { 0x110u, COM_RX_ECU1_DATA0,      Com_RxIndication },
    { 0x111u, COM_RX_ECU1_DATA1,      Com_RxIndication },
    { 0x11Fu, COM_RX_ECU1_STATUS,     Com_RxIndication },
    { 0x120u, COM_RX_ECU2_DATA0,      Com_RxIndication },
    { 0x12Fu, COM_RX_ECU2_STATUS,     Com_RxIndication },
    { 0x130u, COM_RX_ECU3_DATA0,      Com_RxIndication },
    { 0x131u, COM_RX_ECU3_DATA1,      Com_RxIndication },
    { 0x13Fu, COM_RX_ECU3_STATUS,     Com_RxIndication },
    { 0x6F1u, 1u,                     TimeSync_RxIndication },
    { 0x6F2u, 2u,                     TimeSync_RxIndication },
    { 0x6F3u, 3u,                     TimeSync_RxIndication },
};
const uint8 CanIf_NumRxPdus = (uint8)(sizeof(CanIf_RxPduCfg) / sizeof(CanIf_RxPduCfg[0]));

const CanIf_TxPduCfgType CanIf_TxPduCfg[CANIF_NUM_TX_PDUS] = {
    { 0x7E0u },     /* CANIF_TX_DIAG_REQ(1) */
    { 0x7E1u },     /* CANIF_TX_DIAG_REQ(2) */
    { 0x7E2u },     /* CANIF_TX_DIAG_REQ(3) */
    { 0x7DFu },     /* CANIF_TX_DIAG_FUNC   */
    { 0x6F0u },     /* CANIF_TX_TIME_SYNC   */
};
