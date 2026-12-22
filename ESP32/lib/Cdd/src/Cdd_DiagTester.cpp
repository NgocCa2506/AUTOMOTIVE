#include "Cdd_DiagTester.h"
#include "CanIf.h"
#include <Arduino.h>
#include <string.h>

namespace {

QueueHandle_t     cdd_rxQ;
SemaphoreHandle_t cdd_lock;

class CanIfLink : public DiagTester::IDiagLink {
public:
    bool send(const DiagTester::CanFrame& f) override {
        PduIdType pdu;
        if (f.id >= 0x7E0u && f.id <= 0x7E2u) { pdu = CANIF_TX_DIAG_REQ(f.id - 0x7E0u + 1u); }
        else if (f.id == 0x7DFu)              { pdu = CANIF_TX_DIAG_FUNC; }
        else                                  { return false; }
        PduInfoType info;
        info.SduDataPtr = const_cast<uint8 *>(f.data);
        info.SduLength  = f.dlc;
        return CanIf_Transmit(pdu, &info) == E_OK;
    }
    bool receive(DiagTester::CanFrame& f, uint32_t timeoutMs) override {
        uint32_t start = millis();
        for (;;) {
            uint32_t el = millis() - start;
            if (el >= timeoutMs) return false;
            if (xQueueReceive(cdd_rxQ, &f, pdMS_TO_TICKS(timeoutMs - el)) != pdTRUE) return false;
            if (f.id == rxId_) return true;                      /* other ECU: stale, drop */
        }
    }
    void flush() override { xQueueReset(cdd_rxQ); }
    uint32_t nowMs() override { return millis(); }
    void sleepMs(uint32_t ms) override { vTaskDelay(pdMS_TO_TICKS(ms ? ms : 1)); }
    void setResponseId(uint32_t id) override { rxId_ = id; }
private:
    uint32_t rxId_ = 0;
};
CanIfLink cdd_link;

} // namespace

void Cdd_DiagTester_Init(void)
{
    cdd_rxQ  = xQueueCreate(64, sizeof(DiagTester::CanFrame));
    cdd_lock = xSemaphoreCreateMutex();
}

void Cdd_DiagTester_RxIndication(PduIdType ecu, const PduInfoType *info)
{
    DiagTester::CanFrame f;
    if ((cdd_rxQ == nullptr) || (ecu < 1u) || (ecu > 3u) || (info->SduLength > 8u)) { return; }
    f.id  = DiagTester::canIdResp((uint8)ecu);
    f.dlc = (uint8_t)info->SduLength;
    memset(f.data, 0, 8);
    memcpy(f.data, info->SduDataPtr, f.dlc);
    (void)xQueueSend(cdd_rxQ, &f, 0);                         /* full -> dropped, ISO-TP times out */
}

boolean Cdd_DiagTester_Lock(uint32 waitMs)
{
    return (cdd_lock != nullptr && xSemaphoreTake(cdd_lock, pdMS_TO_TICKS(waitMs)) == pdTRUE) ? TRUE : FALSE;
}

void Cdd_DiagTester_Unlock(void) { xSemaphoreGive(cdd_lock); }

DiagTester::IDiagLink& Cdd_DiagTester_GetLink(void) { return cdd_link; }
