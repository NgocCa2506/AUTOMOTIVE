/**
 * @file    DiagTester_IsoTp.h
 * @brief   ISO 15765-2 client side: SF / FF+CF TX honouring the ECU's FC (CTS/WAIT/OVFLW, BS, STmin),
 *          SF / FF+CF RX answering FC CTS BS=0 STmin=0. Padding 0xCC, N_Bs / N_Cr 1000 ms.
 */
#ifndef DIAGTESTER_ISOTP_H
#define DIAGTESTER_ISOTP_H

#include "DiagTester_Types.h"

namespace DiagTester {

class IsoTp {
public:
    enum Result { OK = 0, TIMEOUT = -1, TX_ERROR = -2, PROTOCOL = -3, OVERFLOW_ERR = -4 };
    explicit IsoTp(IDiagLink& link) : link_(link), txId_(0), rxId_(0), functional_(false) {}
    void setIds(uint32_t txId, uint32_t rxId, bool functional = false);
    int  send(const uint8_t* data, uint16_t len);                    /* Result           */
    int  receive(uint8_t* buf, uint16_t max, uint32_t timeoutMs);   /* length or Result */
private:
    bool sendFrame(const uint8_t* d8);
    IDiagLink& link_;
    uint32_t   txId_, rxId_;
    bool       functional_;
};

} // namespace DiagTester

#endif
