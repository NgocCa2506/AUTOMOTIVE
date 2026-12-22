/**
 * @file    CanIf_Cfg.c
 *  App RX (normal) : 0x7E0+n, 0x7DF, 0x6F0                       (3 of 8 filter slots)
 *  App RX (self-test, TST_TARGET != 0) adds: 0x7E8+n, 0x1n0, 0x1n1, 0x1nF, 0x6F0+n (8 of 8)
 */
#include "CanIf.h"
#if !defined(BUILD_TESTER)
#include "CanTp.h"
#endif
#if defined(BUILD_APP)
#include "Com.h"
#endif
#if defined(BUILD_TESTER) || (TST_TARGET != 0)
#include "Tst_Uds.h"
#endif
#if defined(BUILD_APP) && (TST_TARGET != 0)
#include "Tst_ComMon.h"
#include "Tst_TimeSrv.h"
#endif

const CanIf_RxPduCfgType CanIf_RxPduCfg[] = {
#if !defined(BUILD_TESTER)
    { CANID_DIAG_PHYS_REQ(ECU_ID),       CANTP_RX_PHYS,      CanTp_RxIndication },
    { CANID_DIAG_FUNC_REQ,               CANTP_RX_FUNC,      CanTp_RxIndication },
#endif
#if defined(BUILD_APP)
    { CANID_TIME_SYNC,                   COM_RX_TIME_SYNC,   Com_RxIndication },
#endif
#if defined(BUILD_TESTER) || (TST_TARGET != 0)
    { CANID_DIAG_RESP(TST_TARGET),       0u,                 Tst_Uds_RxIndication },
#endif
#if defined(BUILD_APP) && (TST_TARGET != 0)
    /* [test only] self-test listens to its own frames (CAN loopback) */
    { CANID_COM_DATA0(ECU_ID),           0u,                 Tst_ComMon_RxIndication },
    { CANID_COM_DATA1(ECU_ID),           1u,                 Tst_ComMon_RxIndication },
    { CANID_COM_STATUS(ECU_ID),          2u,                 Tst_ComMon_RxIndication },
    { CANID_TIME_REQ(ECU_ID),            0u,                 Tst_TimeSrv_RxIndication },  /* time server */
#endif
};
const uint8 CanIf_NumRxPdus = (uint8)(sizeof(CanIf_RxPduCfg) / sizeof(CanIf_RxPduCfg[0]));

const CanIf_TxPduCfgType CanIf_TxPduCfg[] = {
#if !defined(BUILD_TESTER)
    { CANID_DIAG_RESP(ECU_ID),           CANTP_TX_DIAG,      CanTp_TxConfirmation },
#endif
#if defined(BUILD_APP)
    { CANID_COM_DATA0(ECU_ID),           COM_IPDU_DATA0,     NULL_PTR },
    { CANID_COM_DATA1(ECU_ID),           COM_IPDU_DATA1,     NULL_PTR },
    { CANID_COM_STATUS(ECU_ID),          COM_IPDU_STATUS,    NULL_PTR },
    { CANID_TIME_REQ(ECU_ID),            COM_IPDU_TIME_REQ,  NULL_PTR },
#endif
#if defined(BUILD_TESTER) || (TST_TARGET != 0)
    { CANID_DIAG_PHYS_REQ(TST_TARGET),   0u,                 NULL_PTR },
    { CANID_DIAG_FUNC_REQ,               0u,                 NULL_PTR },
#endif
#if defined(BUILD_APP) && (TST_TARGET != 0)
    { CANID_TIME_SYNC,                   0u,                 NULL_PTR },                  /* time server */
#endif
};
const uint8 CanIf_NumTxPdus = (uint8)(sizeof(CanIf_TxPduCfg) / sizeof(CanIf_TxPduCfg[0]));
