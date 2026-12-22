/**
 * @file    Can.cpp
 * @brief   TWAI register access goes through the ESP-IDF TWAI driver (the controller is
 *          not documented at register level like the bxCAN of the STM32).
 */
#include "Can.h"
#include "CanIf_Cbk.h"
#include "Gw_Cfg.h"
#include "SchM.h"
#include <Arduino.h>
#include <driver/twai.h>

static boolean can_ready = FALSE;
static volatile uint32 can_rxCount = 0u;
static volatile uint32 can_txErr = 0u;

Std_ReturnType Can_Init(void)
{
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)GW_CAN_TX_PIN, (gpio_num_t)GW_CAN_RX_PIN,
                                                          TWAI_MODE_NORMAL);
    g.rx_queue_len = 64;
    g.tx_queue_len = 16;
    twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();      /* filtering done by CanIf */
    can_ready = ((twai_driver_install(&g, &t, &f) == ESP_OK) && (twai_start() == ESP_OK)) ? TRUE : FALSE;
    return (can_ready == TRUE) ? E_OK : E_NOT_OK;
}

boolean Can_IsReady(void) { return can_ready; }

Std_ReturnType Can_Write(uint16 canId, uint8 dlc, const uint8 *data)
{
    twai_message_t m = {};
    if ((can_ready == FALSE) || (dlc > 8u)) { return E_NOT_OK; }
    m.identifier = canId;
    m.data_length_code = dlc;
    memcpy(m.data, data, dlc);
    /* twai_transmit is thread safe; the exclusive area keeps the frame order of one sender */
    if (twai_transmit(&m, pdMS_TO_TICKS(50)) != ESP_OK) {
        SchM_Enter(SCHM_EA_CAN); can_txErr++; SchM_Exit(SCHM_EA_CAN);
        return E_NOT_OK;
    }
    return E_OK;
}

void Can_MainFunction_Read(uint32 waitMs)
{
    twai_message_t m;
    TickType_t wait = pdMS_TO_TICKS(waitMs);
    if (can_ready == FALSE) { vTaskDelay(wait ? wait : 1); return; }
    while (twai_receive(&m, wait) == ESP_OK) {
        wait = 0;                                     /* drain what is queued, then return */
        if ((m.extd != 0u) || (m.rtr != 0u)) { continue; }
        can_rxCount++;
        CanIf_RxIndication((uint16)m.identifier, (uint8)(m.data_length_code > 8u ? 8u : m.data_length_code), m.data);
    }
}

void Can_MainFunction_BusOff(void)
{
    twai_status_info_t st;
    if ((can_ready == TRUE) && (twai_get_status_info(&st) == ESP_OK)) {
        if (st.state == TWAI_STATE_BUS_OFF)      { twai_initiate_recovery(); }
        else if (st.state == TWAI_STATE_STOPPED) { twai_start(); }
    }
}

uint32 Can_GetRxCount(void)      { return can_rxCount; }
uint32 Can_GetTxErrorCount(void) { return can_txErr; }
