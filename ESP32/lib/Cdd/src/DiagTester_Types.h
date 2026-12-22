/**
 * @file    DiagTester_Types.h
 * @brief   [CDD, project-specific] Diagnostic tester (UDS client) of the gateway.
 *
 *  AUTOSAR Classic only standardises the diagnostic SERVER (Dcm) inside an ECU; a tester
 *  that flashes / reads other ECUs is not covered -> implemented as a Complex Device Driver.
 *  The CDD core (DiagTester_*.cpp) is plain C++11 without Arduino / FreeRTOS so it is
 *  compiled and co-simulated on the PC with the real STM32 code (Auto_STM32/Test_Host/cosim).
 *  The ESP32 binding (CanIf, FreeRTOS queue, session lock) is in Cdd_DiagTester.cpp.
 */
#ifndef DIAGTESTER_TYPES_H
#define DIAGTESTER_TYPES_H

#include <stdint.h>
#include <stddef.h>

namespace DiagTester {

static const uint8_t NUM_ECUS = 3;
inline uint32_t canIdReq(uint8_t ecu)  { return 0x7E0u + (ecu - 1u); }
inline uint32_t canIdResp(uint8_t ecu) { return 0x7E8u + (ecu - 1u); }
static const uint32_t CANID_FUNC = 0x7DFu;

struct CanFrame {
    uint32_t id;
    uint8_t  dlc;
    uint8_t  data[8];
};

/** Transport used by ONE diagnostic session; receive() returns only frames of the response ID. */
class IDiagLink {
public:
    virtual ~IDiagLink() {}
    virtual bool     send(const CanFrame& f) = 0;
    virtual bool     receive(CanFrame& f, uint32_t timeoutMs) = 0;
    virtual void     flush() = 0;
    virtual uint32_t nowMs() = 0;
    virtual void     sleepMs(uint32_t ms) = 0;
    virtual void     setResponseId(uint32_t id) = 0;
};

inline void     putU32BE(uint8_t* p, uint32_t v) { p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v); }
inline uint32_t getU32BE(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }
inline uint16_t getU16BE(const uint8_t* p) { return uint16_t((uint16_t(p[0]) << 8) | p[1]); }
inline uint32_t getU24BE(const uint8_t* p) { return (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | p[2]; }
inline uint32_t getU32LE(const uint8_t* p) { return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24); }
inline uint16_t getU16LE(const uint8_t* p) { return uint16_t(p[0] | (p[1] << 8)); }

} // namespace DiagTester

#endif
