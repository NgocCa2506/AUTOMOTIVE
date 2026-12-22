/**
 * @file    LinkProtocol.h
 * @brief   Serial link helpers (plain C++11, no Qt) -> unit tested on the PC.
 *          - LineFramer : '\n' framing with a size limit (garbage without '\n' cannot grow forever)
 *          - LinkWatchdog: "connected to the vehicle" = a valid JSON line within the timeout
 *          - isEsp32Port: CP2102 VID/PID (ESP32 DevKit), never ST-Link / other USB-UART
 */
#ifndef LINKPROTOCOL_H
#define LINKPROTOCOL_H

#include <string>
#include <vector>
#include <stdint.h>

namespace LinkProtocol {

const uint16_t CP2102_VID = 0x10C4;
const uint16_t CP2102_PID = 0xEA60;
bool isEsp32Port(bool hasIds, uint16_t vid, uint16_t pid);

class LineFramer {
public:
    explicit LineFramer(size_t maxLine = 8192) : max_(maxLine), dropping_(false), dropped_(0) {}
    /** Append raw bytes, return the complete lines (without '\r' '\n', empty lines skipped). */
    std::vector<std::string> feed(const char* data, size_t len);
    size_t droppedLines() const { return dropped_; }
    size_t pending() const { return buf_.size(); }
private:
    size_t      max_;
    std::string buf_;
    bool        dropping_;
    size_t      dropped_;
};

class LinkWatchdog {
public:
    explicit LinkWatchdog(uint32_t timeoutMs = 3000) : timeout_(timeoutMs), seen_(false), last_(0) {}
    void     reset() { seen_ = false; }
    void     onValidPacket(uint32_t nowMs) { seen_ = true; last_ = nowMs; }
    bool     connected(uint32_t nowMs) const { return seen_ && uint32_t(nowMs - last_) <= timeout_; }
private:
    uint32_t timeout_;
    bool     seen_;
    uint32_t last_;
};

} // namespace LinkProtocol

#endif
