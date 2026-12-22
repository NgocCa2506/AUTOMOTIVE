/* Host simulation of Mcu / Gpt / Dio / Can / Fls / Spi(BMP280) / I2C(INA219) / backup register */
#ifndef MOCK_MCAL_H
#define MOCK_MCAL_H
#include "Std_Types.h"
#include "Mcu.h"

#define SIM_FLASH_BASE 0x08000000u
#define SIM_FLASH_SIZE 0x10000u
extern uint8   sim_flash[SIM_FLASH_SIZE];
extern int     sim_writeBudget;          /* <0 unlimited; half-words left before "power loss" */
extern uint32  sim_tick;
extern int     sim_resetPending;
extern int     sim_resetCount;
extern int     sim_randomBus;
extern uint32  sim_txFrames;
extern uint32  sim_eraseCount;
extern int     sim_busOff;

/* App emulator hook (test_boot): when set, frames with these IDs go to the hook */
typedef void (*SimHookFn)(uint16 id, const uint8 *d);
extern SimHookFn sim_hook;
extern uint16    sim_hookIds[2];
/* Co-simulation with the ESP32 gateway (Test_Host/cosim) */
typedef void (*SimTapFn)(uint16 id, const uint8 *d);
extern SimTapFn  sim_tap;               /* every frame sent by the ECU / emulated ECU      */
extern int       sim_dropNextFromId;    /* drop the next ECU frame with this ID (0 = off)  */
extern int       sim_flashTiming;       /* 1: erase 20 ms/page, program 60 us/half-word    */
extern int       sim_stminViolations;   /* tester CF to the ECU closer than STmin (1 ms)   */

/* ---- sensors ---- */
typedef struct {
    int     present;        /* 0 = wire unplugged (MISO reads 0xFF)   */
    uint8   chipId;
    uint8   regs[256];
    int     inSpiMode;      /* set by first CS falling edge           */
    uint32  adcT, adcP;     /* values exposed after ctrl_meas written */
} SimBmp;
extern SimBmp  sim_bmp[2];
extern int     sim_spiCorruptedByI2cMode;
extern int     sim_irLevel;                  /* PB7: 1 = HIGH (no obstacle), 0 = LOW (obstacle) */
extern int     sim_inaPresent;
extern uint16  sim_inaReg[8];

void sim_bmp_setup(int idx, int present, uint8 chipId);   /* datasheet example calibration */
void sim_bmp_set_adc_t(int idx, uint32 adcT);
void sim_bmp_set_adc_p(int idx, uint32 adcP);   /* 450000 = 94.6 kPa, 440000 = 96.4, 430000 = 98.1, 415148 = 100.65 */
void sim_ina_setup(int present);
void sim_bus_ms(void);
void sim_bus_inject(uint16 id, const uint8 *d);
void sim_bus_inject_ecu(uint16 id, const uint8 *d);   /* frame of an emulated ECU -> tap only */
int  sim_bus_rx_count(uint16 id);
const uint8 *sim_bus_last(uint16 id);
void sim_bus_clear_log(void);
void sim_flash_erase_all(void);
int  sim_load(const char *path, uint32 addr);
#endif
