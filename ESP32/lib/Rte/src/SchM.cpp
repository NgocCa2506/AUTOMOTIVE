/**
 * @file    SchM.cpp
 * @brief   Exclusive areas on the dual-core ESP32: one FreeRTOS spinlock per area.
 */
#include "SchM.h"
#include <Arduino.h>

static portMUX_TYPE schm_mux[SCHM_EA_COUNT] = {
    portMUX_INITIALIZER_UNLOCKED, portMUX_INITIALIZER_UNLOCKED,
    portMUX_INITIALIZER_UNLOCKED, portMUX_INITIALIZER_UNLOCKED
};

void SchM_Enter(SchM_ExclusiveAreaType ea) { portENTER_CRITICAL(&schm_mux[ea]); }
void SchM_Exit(SchM_ExclusiveAreaType ea)  { portEXIT_CRITICAL(&schm_mux[ea]); }
