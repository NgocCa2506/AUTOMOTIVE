/**
 * @file    EspBridge.h
 * @brief   [TEST ONLY] Access from the co-simulation (C++ with the STM32 headers) to the
 *          ESP32 gateway code (compiled separately with the ESP32 include paths, because both
 *          projects have files called Std_Types.h, CanIf.h, Com.h ...).
 *          ESP32 code under test: CanIf, Com, TimeSync, Rte (Com/StbM ports), Swc_DiagManager,
 *          the whole DiagTester CDD core. Board-only parts (TWAI, FreeRTOS, SPIFFS) are replaced
 *          in esp_side.cpp.
 */
#ifndef ESP_BRIDGE_H
#define ESP_BRIDGE_H

#include <stdint.h>
#include "DiagTester_Services.h"

namespace EspBridge {
typedef void (*StepFn)(void);                     /* advances the ECU simulation by 1 ms */

void init(StepFn step);
void canRx(uint16_t id, const uint8_t *d);        /* ECU frame seen by the ESP32 TWAI   */
DiagTester::IDiagLink &link();                    /* Cdd_DiagTester link (CanIf based)   */
uint32_t framesSent();

struct Status { bool online; uint8_t ir, dtcConfirmed, ver[3], faults; bool dtcActive; };
struct Env    { bool valid; int16_t tempC100; uint32_t pressPa; };
struct Pwr    { bool valid; uint16_t busMv; int16_t currentMa; uint16_t powerMw; };
void readStatus(uint8_t ecu, Status &s);          /* Rte_Read_Com_EcuStatus */
void readEnv(uint8_t ecu, uint8_t idx, Env &e);   /* Rte_Read_Com_EnvSensor */
void readPwr(Pwr &p);                             /* Rte_Read_Com_PwrSensor */

void     setTime(uint32_t unixTime, bool synced); /* StbM                   */
void     setTimeTxEnabled(bool en);               /* false: 0x6F0 lost       */
uint32_t timeAnswers();
uint32_t unknownRx();

int  readDtcs(uint8_t ecu, DiagTester::DtcEntry *out, uint8_t max);   /* Rte_Call_DiagManager_* */
int  clearDtcs(uint8_t ecu);
bool readInfo(uint8_t ecu, DiagTester::EcuInfo &info);
void setDiagBusy(bool busy);                      /* lock held by an OTA     */

/* phase 7: Swc_VehicleData (battery %, tires, mirrors) */
void tick();                                      /* Rte_MainFunction, every simulated ms */
struct Tire    { uint8_t ecu, idx; bool online, valid, fault, lowPressure; uint32_t pressPa; int16_t tempC100; };
struct Vehicle { bool battValid; uint8_t percent; uint16_t mv; int16_t ma; bool charging; Tire tire[4]; bool mirrorLeft, mirrorRight; };
void readVehicle(Vehicle &v);

/* phase 8: Swc_Notification */
struct Notification { uint16_t id; uint8_t kind, ecu; bool read, active; uint32_t dtc, time; uint8_t pos, occurrence, value; };
int  notifications(Notification *out, int max);   /* newest first, returns count */
int  unreadNotifications();
void notificationDtcCleared(uint8_t ecu);         /* what Swc_IviGateway does after a successful clearDtc */
/* phase 9: events posted by Swc_UpdateManager (other task) through the RTE */
void postUpdateOffer(uint8_t ecu, uint8_t major, uint8_t minor, uint8_t patch, uint8_t decision, uint8_t dl);
void postRemoveOffer(uint8_t ecu);
void postOtaResult(uint8_t ecu, uint8_t code);
void markAllRead();
void runGatewayOnly(uint32_t ms);                 /* advance time + gateway loop, ECUs silent (lost / powered off) */
static const int E_BUSY = -100;
}

#endif
