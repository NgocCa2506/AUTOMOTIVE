/**
 * @file    DiagTester_Uds.h
 * @brief   UDS client (ISO 14229-1): one request / one final response.
 *          NRC 0x78 extends the wait to P2* (5000 ms + margin). 7F SID NRC is returned as a
 *          normal response (length 3) -> isNegative() / nrc().
 */
#ifndef DIAGTESTER_UDS_H
#define DIAGTESTER_UDS_H

#include "DiagTester_IsoTp.h"

namespace DiagTester {

class Uds {
public:
    static const uint32_t P2_MS     = 150;    /* contract 50 ms + gateway margin */
    static const uint32_t P2STAR_MS = 5500;   /* contract 5000 ms + margin       */

    explicit Uds(IDiagLink& link) : tp_(link), ecu_(1), pending_(0), totalPending_(0) {}
    void setEcu(uint8_t ecu);
    uint8_t ecu() const { return ecu_; }
    int request(const uint8_t* req, uint16_t len, uint8_t* resp, uint16_t max, uint32_t p2Ms = P2_MS);
    int requestFunctional(const uint8_t* req, uint16_t len);
    uint8_t  pendingCount() const { return pending_; }         /* 0x78 in the last request */
    uint32_t totalPending() const { return totalPending_; }
    static bool    isNegative(const uint8_t* r, int len) { return len >= 3 && r[0] == 0x7F; }
    static uint8_t nrc(const uint8_t* r, int len)        { return isNegative(r, len) ? r[2] : 0; }
private:
    IsoTp    tp_;
    uint8_t  ecu_;
    uint8_t  pending_;
    uint32_t totalPending_;
};

} // namespace DiagTester

#endif
