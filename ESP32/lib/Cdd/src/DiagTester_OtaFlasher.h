/**
 * @file    DiagTester_OtaFlasher.h
 * @brief   OTA sequence, tester side (80_CAN_UDS_CONTRACT.md section 7):
 *   22 F1A0 -> App: 10 03, 10 02 (ECU writes OTA Flag, resets), wait, 22 F1A0 = Boot | Boot: 10 02
 *   31 01 FF00 -> 34 00 44 08004400 size -> 36 BSC data(256) x N -> 37 -> 31 01 FF01 (00)
 *   -> 11 01 -> wait -> 22 F1A0 = App -> 22 F189 = version of the file
 *  0x36 blocks are repeated up to 2 times on timeout (the ECU acks a repeated BSC without
 *  writing twice). Any other failure aborts; the ECU stays in the bootloader -> just retry.
 */
#ifndef DIAGTESTER_OTAFLASHER_H
#define DIAGTESTER_OTAFLASHER_H

#include "DiagTester_Uds.h"
#include "DiagTester_OtaImage.h"

namespace DiagTester {

enum OtaStage {
    OTA_ST_IDLE = 0, OTA_ST_CHECKING, OTA_ST_ENTER_BOOT, OTA_ST_ERASING, OTA_ST_WRITING,
    OTA_ST_VERIFYING, OTA_ST_REBOOTING, OTA_ST_DONE, OTA_ST_FAILED
};
const char* otaStageName(OtaStage s);

/** Optional (phase 9): power-cycle of the ECU (relay) to catch it in the bootloader window
 *  (BOOT_WINDOW_MS = 100 ms after power-on, "10 02" keeps it in the bootloader). */
class IPowerControl {
public:
    virtual ~IPowerControl() {}
    virtual bool powerCycle() = 0;      /* off ~300 ms, then on; returns at power-on */
};

class IOtaProgress {
public:
    virtual ~IOtaProgress() {}
    virtual void onStage(OtaStage s, const char* msg) = 0;
    virtual void onBytes(uint32_t sent, uint32_t total) = 0;
};

struct OtaResult {
    bool        ok;
    OtaStage    failedStage;
    uint8_t     nrc;
    const char* message;
};

class OtaFlasher {
public:
    static const uint16_t BLOCK_DATA    = 256;
    static const uint32_t BOOT_WAIT_MS  = 1000;
    static const uint32_t APP_WAIT_MS   = 1500;
    static const uint8_t  BLOCK_RETRIES = 2;

    OtaFlasher(Uds& uds, IDiagLink& link) : uds_(uds), link_(link), lastNrc_(0), power_(0) {}
    /** ECU silent (hung App): power-cycle + "10 02" every ~15 ms for FORCE_BOOT_MS */
    void setPowerControl(IPowerControl* p) { power_ = p; }
    static const uint32_t FORCE_BOOT_MS = 1500;
    OtaResult run(IOtaSource& src, const OtaHeader& hdr, IOtaProgress& prog);   /* src checked before */
private:
    int  req(const uint8_t* q, uint16_t n, uint32_t p2 = Uds::P2_MS);
    bool expect(int n, uint8_t sid, uint16_t minLen = 1);
    OtaResult fail(OtaStage st, const char* msg);
    Uds&       uds_;
    IDiagLink& link_;
    bool forceBoot();
    uint8_t    rsp_[64];
    uint8_t    lastNrc_;
    IPowerControl* power_;
};

} // namespace DiagTester

#endif
