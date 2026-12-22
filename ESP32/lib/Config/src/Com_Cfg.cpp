/**
 * @file    Com_Cfg.cpp
 */
#include "Com.h"

#define STATUS_SIGNALS(st) \
    { st, 0u, 1u }, { st, 1u, 1u }, { st, 2u, 1u }, { st, 3u, 1u }, \
    { st, 4u, 1u }, { st, 5u, 1u }, { st, 6u, 1u }, { st, 7u, 1u }
#define ENV_SIGNALS(d0, d1) \
    { d0, 0u, 2u }, { d0, 2u, 4u }, { d0, 6u, 1u }, \
    { d1, 0u, 2u }, { d1, 2u, 4u }, { d1, 6u, 1u }
#define UNUSED_SIG { 0xFFu, 0u, 0u }

const Com_SignalCfgType Com_SignalCfg[COM_NUM_SIGNALS] = {
    /* ECU1 */ STATUS_SIGNALS(COM_RX_ECU1_STATUS), ENV_SIGNALS(COM_RX_ECU1_DATA0, COM_RX_ECU1_DATA1),
    /* ECU2 */ STATUS_SIGNALS(COM_RX_ECU2_STATUS),
               { COM_RX_ECU2_DATA0, 0u, 2u }, { COM_RX_ECU2_DATA0, 2u, 2u },
               { COM_RX_ECU2_DATA0, 4u, 2u }, { COM_RX_ECU2_DATA0, 6u, 1u }, UNUSED_SIG, UNUSED_SIG,
    /* ECU3 */ STATUS_SIGNALS(COM_RX_ECU3_STATUS), ENV_SIGNALS(COM_RX_ECU3_DATA0, COM_RX_ECU3_DATA1),
};

const uint8 Com_StatusIPduOfEcu[3] = { COM_RX_ECU1_STATUS, COM_RX_ECU2_STATUS, COM_RX_ECU3_STATUS };
