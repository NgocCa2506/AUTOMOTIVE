/**
 * @file    CanIf_Cfg.h
 * @brief   CanIf PDUs of the gateway (80_CAN_UDS_CONTRACT.md section 2).
 *
 *  RX  0x7E8..0x7EA  UDS responses ECU1..3      -> Cdd_DiagTester  (upper id = ECU 1..3)
 *      0x110 0x111 0x11F 0x120 0x12F 0x130 0x131 0x13F  periodic data -> Com (upper id = Com I-PDU)
 *      0x6F1..0x6F3  time requests ECU1..3      -> TimeSync        (upper id = ECU 1..3)
 *  TX  0x7E0..0x7E2  UDS requests, 0x7DF functional, 0x6F0 time sync
 */
#ifndef CANIF_CFG_H
#define CANIF_CFG_H

#include "ComStack_Types.h"

typedef void (*CanIf_UlRxIndicationFct)(PduIdType rxPduId, const PduInfoType *info);

typedef struct {
    uint16                  canId;
    PduIdType               upperPduId;
    CanIf_UlRxIndicationFct rxIndication;
} CanIf_RxPduCfgType;

typedef struct {
    uint16 canId;
} CanIf_TxPduCfgType;

/* TX PDU IDs */
#define CANIF_TX_DIAG_REQ(ecu)   ((PduIdType)((ecu) - 1u))     /* 0..2 */
#define CANIF_TX_DIAG_FUNC       ((PduIdType)3u)
#define CANIF_TX_TIME_SYNC       ((PduIdType)4u)
#define CANIF_NUM_TX_PDUS        5u

extern const CanIf_RxPduCfgType CanIf_RxPduCfg[];
extern const uint8              CanIf_NumRxPdus;
extern const CanIf_TxPduCfgType CanIf_TxPduCfg[CANIF_NUM_TX_PDUS];

#endif /* CANIF_CFG_H */
