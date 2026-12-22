/**
 * @file    DiagTester_Services.h
 * @brief   DTC / identification reads on top of Uds (50_DTC_STORAGE_2KB.md, 80 section 8):
 *          readDtcs: 19 02 2F, then per DTC 19 06 FF + 19 04 01 | clearDtcs: 14 FFFFFF
 *          readInfo: 22 F1A0 F189 F180
 */
#ifndef DIAGTESTER_SERVICES_H
#define DIAGTESTER_SERVICES_H

#include "DiagTester_Uds.h"

namespace DiagTester {

static const uint8_t  DTC_FF_SIZE    = 12;
static const uint32_t DTC_TS_UNKNOWN = 0xFFFFFFFFu;
static const int      MAX_DTC        = 8;

struct DtcEntry {
    uint32_t dtc;
    uint8_t  status;
    bool     extValid;
    uint8_t  occurrence;
    uint32_t firstTs, lastTs;
    bool     ffValid;
    uint8_t  ff[DTC_FF_SIZE];
};

struct EcuInfo {
    bool    ok;
    uint8_t mode;          /* 0 App, 1 Bootloader */
    uint8_t appVer[3];     /* FF FF FF = none     */
    uint8_t bootVer[3];
};

int  parseDtcList(const uint8_t* r, int len, DtcEntry* out, int max);
bool parseDtcExt(const uint8_t* r, int len, DtcEntry& e);
bool parseDtcSnapshot(const uint8_t* r, int len, DtcEntry& e);
void dtcToText(uint32_t dtc, char* buf);           /* "B1120-13", buf >= 9 */

int  readDtcs(Uds& uds, uint8_t ecu, DtcEntry* out, int max);   /* count, < 0 error */
int  clearDtcs(Uds& uds, uint8_t ecu);                          /* 0 ok, > 0 NRC, < 0 error */
bool readInfo(Uds& uds, uint8_t ecu, EcuInfo& info);

} // namespace DiagTester

#endif
