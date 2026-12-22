/**
 * @file    CanIf_Cfg.h
 * @brief   CanIf PDU IDs + CAN IDs (80_CAN_UDS_CONTRACT.md section 2).
 *          Images: BUILD_BOOT / BUILD_APP (diag server), BUILD_TESTER (test tool only).
 *          TST_TARGET != 0 adds the built-in test client PDUs (test builds only).
 */
#ifndef CANIF_CFG_H
#define CANIF_CFG_H

#include "Ecu_Cfg.h"

/* ---- CAN IDs: diagnostics ---- */
#define CANID_DIAG_PHYS_REQ(ecu)   ((uint16)(0x7E0u + ((uint16)(ecu) - 1u)))
#define CANID_DIAG_RESP(ecu)       ((uint16)(0x7E8u + ((uint16)(ecu) - 1u)))
#define CANID_DIAG_FUNC_REQ        ((uint16)0x7DFu)

/* ---- CAN IDs: application data (100 ms) ---- */
#define CANID_COM_DATA0(ecu)       ((uint16)(0x100u + ((uint16)(ecu) << 4)))          /* 0x110/0x120/0x130 */
#define CANID_COM_DATA1(ecu)       ((uint16)(0x101u + ((uint16)(ecu) << 4)))          /* 0x111/ -   /0x131 */
#define CANID_COM_STATUS(ecu)      ((uint16)(0x10Fu + ((uint16)(ecu) << 4)))          /* 0x11F/0x12F/0x13F */

/* ---- CAN IDs: time (DTC timestamp) ---- */
#define CANID_TIME_REQ(ecu)        ((uint16)(0x6F0u + (uint16)(ecu)))                 /* ECU -> ESP32      */
#define CANID_TIME_SYNC            ((uint16)0x6F0u)                                   /* ESP32 -> all      */

/* ---- TX PDU IDs ---- */
#if defined(BUILD_TESTER)
  #define CANIF_TX_TESTER_PHYS     0u
  #define CANIF_TX_TESTER_FUNC     1u
#else
  #define CANIF_TX_DIAG_RESP       0u
  #if defined(BUILD_APP)
    #define CANIF_TX_COM_DATA0     1u
    #define CANIF_TX_COM_DATA1     2u
    #define CANIF_TX_COM_STATUS    3u
    #define CANIF_TX_COM_TIME_REQ  4u
    #define CANIF_TX_TST_BASE      5u
  #else
    #define CANIF_TX_TST_BASE      1u
  #endif
  #if (TST_TARGET != 0)
    #define CANIF_TX_TESTER_PHYS   (CANIF_TX_TST_BASE + 0u)
    #define CANIF_TX_TESTER_FUNC   (CANIF_TX_TST_BASE + 1u)
    #define CANIF_TX_TESTER_TIME   (CANIF_TX_TST_BASE + 2u)
  #endif
#endif

extern const CanIf_RxPduCfgType CanIf_RxPduCfg[];
extern const uint8              CanIf_NumRxPdus;
extern const CanIf_TxPduCfgType CanIf_TxPduCfg[];
extern const uint8              CanIf_NumTxPdus;

#endif /* CANIF_CFG_H */
