/**
 * @file    UpdateText.h
 * @brief   Phase 9 display rules (plain C++11, UTF-8, no Qt) -> unit tested in tests/core:
 *          update offer / OTA result texts, buttons of an offer, lock menu, progress step names.
 */
#ifndef UPDATETEXT_H
#define UPDATETEXT_H

#include <string>
#include "NotificationText.h"

namespace UpdateText {

/* offer: decision "pending|accepted|rejected", download "none|downloading|ready|error" */
NotificationText::Summary offerSummary(int ecu, const std::string& version, const std::string& running,
                                       const std::string& decision, const std::string& download, const std::string& message);
/* result "updated|kept|restored|service" (empty: phase 8 item -> success flag) */
NotificationText::Summary otaSummary(int ecu, const std::string& result, bool success,
                                     const std::string& version, const std::string& message);

struct OfferActions {
    bool accept;      /* "Chấp nhận"          */
    bool reject;      /* "Từ chối"            */
    bool retry;       /* "Tải lại"            */
    std::string state;/* one line under the title */
};
OfferActions offerActions(const std::string& decision, const std::string& download, bool connected, bool busy);

struct LockMenu {
    bool lock;            /* Khóa / Mở cửa (always, local)              */
    bool powerOff;        /* Tắt máy                                     */
    bool updateOff;       /* Cập nhật và tắt máy                         */
    bool updateRestart;   /* Cập nhật và khởi động lại                   */
    bool start;           /* Khởi động xe                                */
    bool updatesDisabled; /* update entries shown but disabled (battery) */
    std::string note;     /* reason shown in the menu                    */
};
/** vehicleState "RUNNING" | "STOPPED" | other (unknown) */
LockMenu lockMenu(bool connected, const std::string& vehicleState, bool anyReady, bool lowBattery, bool busy);

std::string stepText(const std::string& step);       /* "writing" -> "Đang nạp firmware" */
std::string resultText(const std::string& result);   /* per ECU line of the final screen  */

} // namespace UpdateText

#endif
