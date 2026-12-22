/**
 * @file    Com_Cfg.c
 */
#include "Com.h"
#include "CanIf.h"
#include "Rte.h"

const Com_IPduCfgType Com_IPduCfg[COM_NUM_IPDUS] = {
    /* CanIf TX PDU          enabled                                 periodic init */
    { CANIF_TX_COM_DATA0,    TRUE,                                   TRUE,    0x00u },
    { CANIF_TX_COM_DATA1,    (ECU_NUM_BMP280 > 1u) ? TRUE : FALSE,   TRUE,    0x00u },
    { CANIF_TX_COM_STATUS,   TRUE,                                   TRUE,    0x00u },
    { CANIF_TX_COM_TIME_REQ, TRUE,                                   FALSE,   0x00u },
};

const Com_SignalCfgType Com_SignalCfg[COM_NUM_SIGNALS] = {
#if (ECU_NUM_BMP280 > 0u)
    { COM_IPDU_DATA0, 0u, 2u }, { COM_IPDU_DATA0, 2u, 4u }, { COM_IPDU_DATA0, 6u, 1u }, { COM_IPDU_DATA0, 7u, 1u },
    { COM_IPDU_DATA1, 0u, 2u }, { COM_IPDU_DATA1, 2u, 4u }, { COM_IPDU_DATA1, 6u, 1u }, { COM_IPDU_DATA1, 7u, 1u },
#endif
#if (ECU_HAS_INA219 == 1u)
    { COM_IPDU_DATA0, 0u, 2u }, { COM_IPDU_DATA0, 2u, 2u }, { COM_IPDU_DATA0, 4u, 2u },
    { COM_IPDU_DATA0, 6u, 1u }, { COM_IPDU_DATA0, 7u, 1u },
#endif
    { COM_IPDU_STATUS, 0u, 1u },   /* IR          */
    { COM_IPDU_STATUS, 1u, 1u },   /* DTC count   */
    { COM_IPDU_STATUS, 2u, 1u },   /* DTC active  */
    { COM_IPDU_STATUS, 3u, 1u },   /* ver major   */
    { COM_IPDU_STATUS, 4u, 1u },   /* ver minor   */
    { COM_IPDU_STATUS, 5u, 1u },   /* ver patch   */
    { COM_IPDU_STATUS, 6u, 1u },   /* faults      */
    { COM_IPDU_STATUS, 7u, 1u },   /* alive       */
    { COM_IPDU_TIME_REQ, 0u, 1u }, /* request     */
};

const Com_RxNotificationFct Com_RxNotification[COM_NUM_RX_IPDUS] = {
    Rte_COMCbk_TimeSync,
};
