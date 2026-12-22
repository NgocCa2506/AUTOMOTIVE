/**
 * @file    NotificationText.h
 * @brief   Texts of the notifications (plain C++11, UTF-8, no Qt) -> unit tested in tests/core. Phase 8.
 *          The IVI maps (ECU, DTC) to a Vietnamese name / description / location (contract 50/70)
 *          and decodes the 12-byte freeze frame of the STM32 Dem.
 */
#ifndef NOTIFICATIONTEXT_H
#define NOTIFICATIONTEXT_H

#include <stdint.h>
#include <string>
#include <utility>
#include <vector>

namespace NotificationText {

enum Kind { KindDtc = 1, KindBattery = 2, KindOta = 3, KindEcu = 4 };
enum Severity { SevInfo = 0, SevOk, SevWarning, SevError };

struct DtcInfo {
    std::string name;          /* "Áp suất lốp thấp"                       */
    std::string description;   /* what it means / what to check             */
    std::string location;      /* "Lốp trước phải", "MCU2 (pin)"            */
};

/** pos: 0..3 = FL FR RL RR, -1 = none */
DtcInfo     dtcInfo(int ecu, uint32_t dtc, int pos);
std::string dtcText(uint32_t dtc);                 /* "B1142-16" */
std::string tireName(int pos);                     /* "Lốp trước trái" ... "" */

struct Summary {
    std::string title;
    std::string subtitle;
    Severity    severity;
};
Summary summary(int kind, int ecu, uint32_t dtc, int pos, bool active, int percent, bool otaSuccess,
                const std::string& version, const std::string& message);

/** Freeze frame (24 hex chars) -> label / value rows. ECU2 = power layout, ECU1/3 = environment layout. */
std::vector<std::pair<std::string, std::string> > decodeFreezeFrame(int ecu, const std::string& hex);

} // namespace NotificationText

#endif
