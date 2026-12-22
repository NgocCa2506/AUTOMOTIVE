#include "UpdateText.h"
#include <cstdio>

namespace UpdateText {

using NotificationText::Summary;

Summary offerSummary(int ecu, const std::string& version, const std::string& running,
                     const std::string& decision, const std::string& download, const std::string& message)
{
    Summary s;
    char b[96];
    std::snprintf(b, sizeof b, "Có bản cập nhật MCU%d v%s", ecu, version.c_str());
    s.title = b;
    if (decision == "accepted") {
        if (download == "ready")            { s.subtitle = "Đã tải xong · cập nhật khi tắt máy"; s.severity = NotificationText::SevOk; }
        else if (download == "downloading") { s.subtitle = "Đang tải..."; s.severity = NotificationText::SevInfo; }
        else if (download == "error")       { s.subtitle = message.empty() ? "Tải thất bại" : message; s.severity = NotificationText::SevError; }
        else                                { s.subtitle = "Đã chấp nhận · chờ tải"; s.severity = NotificationText::SevInfo; }
    } else if (decision == "rejected") {
        s.subtitle = "Đã từ chối · sẽ nhắc lại lần khởi động sau";
        s.severity = NotificationText::SevInfo;
    } else {
        s.subtitle = "Đang chạy v" + running + " · chạm để chấp nhận / từ chối";
        s.severity = NotificationText::SevWarning;
    }
    return s;
}

Summary otaSummary(int ecu, const std::string& result, bool success, const std::string& version, const std::string& message)
{
    Summary s;
    char b[96];
    const std::string r = result.empty() ? (success ? "updated" : "kept") : result;
    if (r == "updated") {
        std::snprintf(b, sizeof b, "Cập nhật MCU%d thành công", ecu);
        s.subtitle = "Phiên bản " + version; s.severity = NotificationText::SevOk;
    } else if (r == "restored") {
        std::snprintf(b, sizeof b, "Cập nhật MCU%d thất bại", ecu);
        s.subtitle = "Đã khôi phục bản " + version; s.severity = NotificationText::SevWarning;
    } else if (r == "service") {
        std::snprintf(b, sizeof b, "MCU%d cần bảo dưỡng", ecu);
        s.subtitle = "Cập nhật và khôi phục đều lỗi"; s.severity = NotificationText::SevError;
    } else {
        std::snprintf(b, sizeof b, "Cập nhật MCU%d thất bại", ecu);
        s.subtitle = message.empty() ? "Phiên bản cũ vẫn chạy" : message; s.severity = NotificationText::SevError;
    }
    s.title = b;
    return s;
}

OfferActions offerActions(const std::string& decision, const std::string& download, bool connected, bool busy)
{
    OfferActions a = { false, false, false, "" };
    if (!connected) { a.state = "Không kết nối với xe"; return a; }
    if (busy)       { a.state = "Đang cập nhật"; return a; }
    if (decision == "accepted") {
        a.reject = true;                                   /* change of mind before the install */
        a.retry = (download == "error");
        a.state = download == "ready" ? "Sẵn sàng – chọn \"Cập nhật và tắt máy\" ở biểu tượng ổ khóa"
                : download == "downloading" ? "Đang tải bản cập nhật"
                : download == "error" ? "Tải thất bại – bấm Tải lại" : "Chờ tải";
    } else if (decision == "rejected") {
        a.accept = true;
        a.state = "Đã từ chối";
    } else {
        a.accept = true;
        a.reject = true;
        a.state = "Chờ bạn quyết định";
    }
    return a;
}

LockMenu lockMenu(bool connected, const std::string& vehicleState, bool anyReady, bool lowBattery, bool busy)
{
    LockMenu m = { true, false, false, false, false, false, "" };
    if (!connected) { m.note = "Không kết nối với xe"; return m; }
    if (busy) { m.lock = false; m.note = "Đang cập nhật, vui lòng chờ"; return m; }
    if (vehicleState == "RUNNING") {
        m.powerOff = true;
        if (anyReady) {
            m.updateOff = m.updateRestart = true;
            if (lowBattery) { m.updatesDisabled = true; m.note = "Pin yếu – không thể cập nhật"; }
        }
    } else {
        m.start = true;
        if (anyReady) {                                    /* car already off: update can run now */
            m.updateOff = m.updateRestart = true;
            if (lowBattery) { m.updatesDisabled = true; m.note = "Pin yếu – không thể cập nhật"; }
        }
    }
    return m;
}

std::string stepText(const std::string& s)
{
    if (s == "prepare")    return "Chuẩn bị";
    if (s == "start")      return "Bắt đầu";
    if (s == "checking")   return "Kiểm tra file";
    if (s == "enter_boot") return "Vào chế độ nạp";
    if (s == "erasing")    return "Xóa bộ nhớ";
    if (s == "writing")    return "Đang nạp firmware";
    if (s == "verifying")  return "ECU kiểm tra CRC";
    if (s == "rebooting")  return "Khởi động phiên bản mới";
    if (s == "trial")      return "Chạy thử 10 giây";
    if (s == "retrying")   return "Thử lại";
    if (s == "restoring")  return "Khôi phục bản cũ";
    if (s == "restart")    return "Khởi động lại hệ thống";
    if (s == "power_off")  return "Tắt máy";
    return s;
}

std::string resultText(const std::string& r)
{
    if (r == "updated")  return "Cập nhật thành công";
    if (r == "restored") return "Thất bại – đã khôi phục bản cũ";
    if (r == "kept")     return "Thất bại – bản cũ vẫn chạy";
    if (r == "service")  return "Cần bảo dưỡng";
    if (r == "noBackup") return "Bỏ qua – chưa có bản sao lưu";
    if (r == "notReady") return "Bỏ qua – file chưa sẵn sàng";
    return "Không cập nhật";
}

} // namespace UpdateText
