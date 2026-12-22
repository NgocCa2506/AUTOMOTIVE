/**
 * @file    Update_Logic.h
 * @brief   Portable OTA policy of the gateway (phase 9, plain C++11) -> unit tested on the PC and run
 *          against the real STM32 bootloader in the co-simulation.
 *
 *  updateEcu(): the ECU must never be left in its bootloader (ESP32/docs/STM32_OTA.md section C)
 *    1. a verified BACKUP (= running firmware) and a verified UPDATE file must exist
 *    2. flash UPDATE; failure BEFORE the erase (ECU did not enter the bootloader) -> KEPT_OLD
 *    3. failure after the erase -> retry 2 times (file re-checked / re-downloaded before each retry);
 *       written but the new App does not start / wrong version -> no retry (same file), go to 5
 *    4. success -> trial run (ECU online + right version for trialMs) -> UPDATED (update becomes backup)
 *    5. still failing / trial failed -> flash BACKUP + trial -> RESTORED, else NEEDS_SERVICE
 *       (in-progress mark kept -> recoverEcu() at the next start)
 *  Order of several ECUs: MCU1 -> MCU3 -> MCU2 (MCU2 measures the battery, flashed last).
 */
#ifndef UPDATE_LOGIC_H
#define UPDATE_LOGIC_H

#include "DiagTester_OtaFlasher.h"

namespace Upd {

struct Version { uint8_t v[3]; };
bool parseVersion(const char* s, Version& out);            /* "1.2.3" (also "mcu1-1.2.3") */
int  compareVersion(const uint8_t a[3], const uint8_t b[3]); /* <0, 0, >0 */
bool versionUnknown(const uint8_t v[3]);                    /* FF FF FF */

enum Slot { SLOT_UPDATE = 0, SLOT_BACKUP = 1 };

enum Result {
    R_NONE = 0,
    R_UPDATED,             /* new version runs                                         */
    R_KEPT_OLD,            /* failed before the erase, old version still runs          */
    R_RESTORED,            /* update failed, backup flashed back, old version runs     */
    R_NEEDS_SERVICE,       /* update and backup failed: ECU in bootloader              */
    R_NO_BACKUP,           /* refused: no verified backup of the running version       */
    R_NOT_READY            /* refused: update file missing / invalid                   */
};
const char* resultText(Result r);

class IEnv {
public:
    virtual ~IEnv() {}
    /** full check of the stored file (header, CRC, vectors, ECU id); hdr filled on success */
    virtual bool verifyFile(uint8_t ecu, Slot s, DiagTester::OtaHeader& hdr) = 0;
    /** download the update file again (Wi-Fi); true if it verifies afterwards */
    virtual bool refetchUpdate(uint8_t ecu) = 0;
    virtual DiagTester::OtaResult flash(uint8_t ecu, Slot s) = 0;
    /** ECU runs 'ver' and stays alive for 'ms' */
    virtual bool trial(uint8_t ecu, const uint8_t ver[3], uint32_t ms) = 0;
    virtual void promoteUpdate(uint8_t ecu) = 0;          /* update file becomes the backup */
    virtual void setInProgress(uint8_t ecu, bool on) = 0; /* persisted (power loss)         */
    virtual void onStep(uint8_t ecu, const char* step) = 0;
};

struct Outcome {
    Result   result;
    uint8_t  attempts;      /* flash attempts of the update        */
    uint8_t  nrc;           /* last NRC                             */
    uint8_t  ver[3];        /* version running after the operation  */
    char     msg[48];
};

struct Policy {
    uint8_t  retries;       /* 2: retry twice after the first failure */
    uint32_t trialMs;       /* 10000                                  */
};
static const Policy DEFAULT_POLICY = { 2, 10000 };

Outcome updateEcu(IEnv& env, uint8_t ecu, const Policy& p = DEFAULT_POLICY);
Outcome recoverEcu(IEnv& env, uint8_t ecu, const Policy& p = DEFAULT_POLICY);   /* flash the backup */

/** Supabase row -> (ECU, version). Columns `ecu` (int, 0 = missing) and `version` ("1.0.1" or
 *  "mcu1-1.0.1") are used first; old rows without them: from the file name "ota_mcu<N>_v<x.y.z>.bin". */
bool catalogRow(int ecuCol, const char* versionCol, const char* name, uint8_t& ecu, Version& ver);

/** ECUs to update in the fixed order 1, 3, 2; returns the count */
uint8_t updateOrder(const bool selected[4], uint8_t out[3]);

} // namespace Upd

#endif
