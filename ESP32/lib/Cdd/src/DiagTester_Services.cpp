#include "DiagTester_Services.h"
#include <string.h>

namespace DiagTester {

int parseDtcList(const uint8_t* r, int len, DtcEntry* out, int max)
{
    if (len < 3 || r[0] != 0x59 || r[1] != 0x02 || ((len - 3) % 4) != 0) return -1;
    int n = 0;
    for (int i = 3; i + 3 < len && n < max; i += 4, ++n) {
        memset(&out[n], 0, sizeof(DtcEntry));
        out[n].dtc = getU24BE(&r[i]);
        out[n].status = r[i + 3];
        out[n].firstTs = out[n].lastTs = DTC_TS_UNKNOWN;
    }
    return n;
}

bool parseDtcExt(const uint8_t* r, int len, DtcEntry& e)
{
    if (len < 6 || r[0] != 0x59 || r[1] != 0x06 || getU24BE(&r[2]) != e.dtc) return false;
    e.status = r[5];
    int i = 6;
    while (i < len) {
        uint8_t rec = r[i++];
        if (rec == 0x01 && i + 1 <= len)      { e.occurrence = r[i]; i += 1; }
        else if (rec == 0x10 && i + 4 <= len) { e.firstTs = getU32BE(&r[i]); i += 4; }
        else if (rec == 0x11 && i + 4 <= len) { e.lastTs = getU32BE(&r[i]); i += 4; }
        else return false;
    }
    e.extValid = true;
    return true;
}

bool parseDtcSnapshot(const uint8_t* r, int len, DtcEntry& e)
{
    if (len < 6 || r[0] != 0x59 || r[1] != 0x04 || getU24BE(&r[2]) != e.dtc) return false;
    if (len == 6) { e.ffValid = false; return true; }
    if (len != 6 + 4 + DTC_FF_SIZE || r[6] != 0x01 || r[7] != 0x01 || getU16BE(&r[8]) != 0x0100) return false;
    memcpy(e.ff, &r[10], DTC_FF_SIZE);
    e.ffValid = true;
    return true;
}

void dtcToText(uint32_t dtc, char* buf)
{
    static const char sys[4] = { 'P', 'C', 'B', 'U' };
    static const char hex[] = "0123456789ABCDEF";
    uint8_t hi = uint8_t(dtc >> 16), mid = uint8_t(dtc >> 8), ft = uint8_t(dtc);
    buf[0] = sys[hi >> 6];
    buf[1] = hex[(hi >> 4) & 0x3];
    buf[2] = hex[hi & 0xF];
    buf[3] = hex[mid >> 4];
    buf[4] = hex[mid & 0xF];
    buf[5] = '-';
    buf[6] = hex[ft >> 4];
    buf[7] = hex[ft & 0xF];
    buf[8] = 0;
}

int readDtcs(Uds& uds, uint8_t ecu, DtcEntry* out, int max)
{
    static const uint8_t qList[] = { 0x19, 0x02, 0x2F };   /* TF TFTOC PDTC CDTC TFSLC */
    uint8_t rsp[64];
    uds.setEcu(ecu);
    int n = uds.request(qList, sizeof(qList), rsp, sizeof(rsp));
    if (n < 0) return n;
    if (Uds::isNegative(rsp, n)) return -10 - rsp[2];
    int cnt = parseDtcList(rsp, n, out, max);
    if (cnt < 0) return -3;
    for (int i = 0; i < cnt; ++i) {
        uint8_t q[6] = { 0x19, 0x06, uint8_t(out[i].dtc >> 16), uint8_t(out[i].dtc >> 8), uint8_t(out[i].dtc), 0xFF };
        n = uds.request(q, sizeof(q), rsp, sizeof(rsp));
        if (n > 0) (void)parseDtcExt(rsp, n, out[i]);
        q[1] = 0x04; q[5] = 0x01;
        n = uds.request(q, sizeof(q), rsp, sizeof(rsp));
        if (n > 0) (void)parseDtcSnapshot(rsp, n, out[i]);
    }
    return cnt;
}

int clearDtcs(Uds& uds, uint8_t ecu)
{
    static const uint8_t q[] = { 0x14, 0xFF, 0xFF, 0xFF };
    uint8_t rsp[16];
    uds.setEcu(ecu);
    int n = uds.request(q, sizeof(q), rsp, sizeof(rsp));
    if (n < 0) return n;
    if (n >= 1 && rsp[0] == 0x54) return 0;
    return Uds::nrc(rsp, n) ? Uds::nrc(rsp, n) : -3;
}

bool readInfo(Uds& uds, uint8_t ecu, EcuInfo& info)
{
    static const uint8_t q[] = { 0x22, 0xF1, 0xA0, 0xF1, 0x89, 0xF1, 0x80 };
    uint8_t rsp[32];
    info.ok = false;
    uds.setEcu(ecu);
    int n = uds.request(q, sizeof(q), rsp, sizeof(rsp));
    if (n != 15 || rsp[0] != 0x62 || getU16BE(&rsp[1]) != 0xF1A0 || getU16BE(&rsp[5]) != 0xF189 ||
        getU16BE(&rsp[10]) != 0xF180) return false;
    info.mode = rsp[4];
    for (int i = 0; i < 3; ++i) { info.appVer[i] = rsp[7 + i]; info.bootVer[i] = rsp[12 + i]; }
    info.ok = true;
    return true;
}

} // namespace DiagTester
