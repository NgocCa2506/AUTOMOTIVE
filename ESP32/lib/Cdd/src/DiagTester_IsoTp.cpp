#include "DiagTester_IsoTp.h"
#include <string.h>

namespace DiagTester {

static const uint32_t N_TIMEOUT_MS = 1000;
static const uint8_t  PAD = 0xCC;

void IsoTp::setIds(uint32_t txId, uint32_t rxId, bool functional)
{
    txId_ = txId;
    rxId_ = rxId;
    functional_ = functional;
    link_.setResponseId(rxId);
}

bool IsoTp::sendFrame(const uint8_t* d8)
{
    CanFrame f;
    f.id = txId_;
    f.dlc = 8;
    memcpy(f.data, d8, 8);
    return link_.send(f);
}

int IsoTp::send(const uint8_t* data, uint16_t len)
{
    uint8_t f[8];
    if (len == 0 || len > 4095) return PROTOCOL;
    if (functional_ && len > 7) return PROTOCOL;
    link_.flush();

    memset(f, PAD, 8);
    if (len <= 7) {
        f[0] = uint8_t(len);
        memcpy(&f[1], data, len);
        return sendFrame(f) ? OK : TX_ERROR;
    }
    f[0] = uint8_t(0x10 | (len >> 8));
    f[1] = uint8_t(len);
    memcpy(&f[2], data, 6);
    if (!sendFrame(f)) return TX_ERROR;

    uint16_t off = 6;
    uint8_t  sn = 1;
    while (off < len) {
        uint8_t bs = 0, stMin = 0;
        for (;;) {                                                     /* wait for FC */
            CanFrame fc;
            if (!link_.receive(fc, N_TIMEOUT_MS)) return TIMEOUT;
            if (fc.dlc < 3 || (fc.data[0] >> 4) != 3) continue;
            uint8_t fs = fc.data[0] & 0x0F;
            if (fs == 1) continue;                                     /* WAIT */
            if (fs != 0) return OVERFLOW_ERR;
            bs = fc.data[1];
            stMin = (fc.data[2] <= 0x7F) ? fc.data[2] : 1;            /* 100..900 us -> 1 ms */
            break;
        }
        uint8_t inBlock = 0;
        while (off < len) {
            uint16_t n = uint16_t(len - off);
            if (n > 7) n = 7;
            memset(f, PAD, 8);
            f[0] = uint8_t(0x20 | sn);
            memcpy(&f[1], &data[off], n);
            if (stMin) link_.sleepMs(uint32_t(stMin) + 1u);          /* strictly more than STmin */
            if (!sendFrame(f)) return TX_ERROR;
            off = uint16_t(off + n);
            sn = uint8_t((sn + 1) & 0x0F);
            if (bs != 0 && ++inBlock >= bs) break;
        }
    }
    return OK;
}

int IsoTp::receive(uint8_t* buf, uint16_t max, uint32_t timeoutMs)
{
    CanFrame f;
    if (!link_.receive(f, timeoutMs)) return TIMEOUT;
    uint8_t pci = f.data[0] >> 4;
    if (pci == 0) {
        uint8_t n = f.data[0] & 0x0F;
        if (n == 0 || n > 7 || n > f.dlc - 1 || n > max) return PROTOCOL;
        memcpy(buf, &f.data[1], n);
        return n;
    }
    if (pci != 1 || f.dlc < 8) return PROTOCOL;
    uint16_t total = uint16_t(((f.data[0] & 0x0F) << 8) | f.data[1]);
    if (total > max) return OVERFLOW_ERR;
    memcpy(buf, &f.data[2], 6);
    uint16_t got = 6;
    uint8_t  sn = 1;
    uint8_t  fc[8];
    memset(fc, PAD, 8);
    fc[0] = 0x30; fc[1] = 0x00; fc[2] = 0x00;
    if (!sendFrame(fc)) return TX_ERROR;
    while (got < total) {
        CanFrame cf;
        if (!link_.receive(cf, N_TIMEOUT_MS)) return TIMEOUT;
        if ((cf.data[0] >> 4) != 2) continue;
        if ((cf.data[0] & 0x0F) != sn) return PROTOCOL;
        uint16_t n = uint16_t(total - got);
        if (n > 7) n = 7;
        memcpy(&buf[got], &cf.data[1], n);
        got = uint16_t(got + n);
        sn = uint8_t((sn + 1) & 0x0F);
    }
    return total;
}

} // namespace DiagTester
