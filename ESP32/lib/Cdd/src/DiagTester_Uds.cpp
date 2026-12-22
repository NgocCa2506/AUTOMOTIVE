#include "DiagTester_Uds.h"

namespace DiagTester {

void Uds::setEcu(uint8_t ecu)
{
    ecu_ = ecu;
    tp_.setIds(canIdReq(ecu), canIdResp(ecu), false);
}

int Uds::request(const uint8_t* req, uint16_t len, uint8_t* resp, uint16_t max, uint32_t p2Ms)
{
    tp_.setIds(canIdReq(ecu_), canIdResp(ecu_), false);
    pending_ = 0;
    int r = tp_.send(req, len);
    if (r != IsoTp::OK) return r;
    uint32_t timeout = p2Ms;
    for (;;) {
        int n = tp_.receive(resp, max, timeout);
        if (n < 0) return n;
        if (n == 3 && resp[0] == 0x7F && resp[1] == req[0] && resp[2] == 0x78) {
            ++pending_;
            ++totalPending_;
            timeout = P2STAR_MS;
            continue;
        }
        if (n >= 1 && resp[0] != uint8_t(req[0] + 0x40) && !(resp[0] == 0x7F && n >= 2 && resp[1] == req[0])) {
            continue;                                            /* stale / unrelated response */
        }
        return n;
    }
}

int Uds::requestFunctional(const uint8_t* req, uint16_t len)
{
    tp_.setIds(CANID_FUNC, canIdResp(ecu_), true);
    int r = tp_.send(req, len);
    tp_.setIds(canIdReq(ecu_), canIdResp(ecu_), false);
    return r;
}

} // namespace DiagTester
