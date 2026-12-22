#include "Port.h"
#include "Gw_Cfg.h"
#include <Arduino.h>

static const Port_PinConfigType Port_Pins[] = {
    /* relay: start OFF, IoHwAb_Init() applies GW_ECU_POWER_AT_BOOT */
    { GW_RELAY_PIN, 1u, (GW_RELAY_ACTIVE_HIGH != 0) ? STD_LOW : STD_HIGH },
    /* status LED: start off */
    { GW_LED_PIN, 1u, (GW_LED_ACTIVE_HIGH != 0) ? STD_LOW : STD_HIGH },
};

void Port_Init(void)
{
    for (const Port_PinConfigType &p : Port_Pins) {
        if (p.output != 0u) {
            digitalWrite(p.pin, p.initLevel == STD_HIGH ? HIGH : LOW);
            pinMode(p.pin, OUTPUT);
        } else {
            pinMode(p.pin, INPUT);
        }
    }
}
