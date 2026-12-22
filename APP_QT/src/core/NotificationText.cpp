#include "NotificationText.h"
#include <cstdio>

namespace NotificationText {

std::string dtcText(uint32_t dtc)
{
    static const char sys[4] = { 'P', 'C', 'B', 'U' };
    char b[12];
    unsigned hi = (dtc >> 16) & 0xFF, mid = (dtc >> 8) & 0xFF, ft = dtc & 0xFF;
    std::snprintf(b, sizeof b, "%c%01X%01X%02X-%02X", sys[hi >> 6], (hi >> 4) & 0x3, hi & 0xF, mid, ft);
    return b;
}

std::string tireName(int pos)
{
    switch (pos) {
    case 0: return "Lốp trước trái";
    case 1: return "Lốp trước phải";
    case 2: return "Lốp sau trái";
    case 3: return "Lốp sau phải";
    default: return "";
    }
}

static std::string ecuName(int ecu)
{
    switch (ecu) {
    case 1: return "MCU1 (lốp trước, gương trái)";
    case 2: return "MCU2 (pin)";
    case 3: return "MCU3 (lốp sau, gương phải)";
    default: return "Không rõ ECU";
    }
}

DtcInfo dtcInfo(int ecu, uint32_t dtc, int pos)
{
    DtcInfo d;
    d.location = (pos >= 0 && pos <= 3) ? tireName(pos) : ecuName(ecu);
    switch (dtc) {
    case 0x911013: case 0x912013:
        d.name = "Lỗi cảm biến áp suất lốp";
        d.description = "Cảm biến BMP280 không phản hồi hoặc sai mã chip. Kiểm tra dây SPI (SCK/MISO/MOSI), chân CS và nguồn 3.3 V.";
        break;
    case 0x913098:
        d.name = "Nhiệt độ lốp cao";
        d.description = "Nhiệt độ đo được trên 40 °C (hết lỗi khi dưới 38 °C).";
        d.location = (ecu == 1) ? "Cụm lốp trước (MCU1)" : (ecu == 3 ? "Cụm lốp sau (MCU3)" : ecuName(ecu));
        break;
    case 0x914116: case 0x914216:
        d.name = "Áp suất lốp thấp";
        d.description = "Áp suất dưới 95 kPa (hết lỗi khi trên 97 kPa). Kiểm tra lốp.";
        break;
    case 0x921013:
        d.name = "Lỗi cảm biến pin";
        d.description = "INA219 không phản hồi hoặc mất cấu hình. Kiểm tra dây I2C (SCL PB6, SDA PB7) và nguồn.";
        break;
    case 0x922019:
        d.name = "Dòng điện pin quá lớn";
        d.description = "Dòng điện vượt 500 mA (hết lỗi khi dưới 450 mA).";
        break;
    case 0x923016:
        d.name = "Điện áp pin thấp";
        d.description = "Điện áp pin dưới 9.6 V (3.2 V/cell, hết lỗi khi trên 9.9 V). Hãy sạc pin.";
        break;
    case 0xC07388:
        d.name = "Lỗi bus CAN (bus-off)";
        d.description = "ECU bị ngắt khỏi bus CAN do lỗi truyền. Kiểm tra dây CANH/CANL và điện trở 120 Ω ở 2 đầu bus.";
        d.location = ecuName(ecu);
        break;
    default:
        d.name = "Mã lỗi " + dtcText(dtc);
        d.description = "Mã lỗi chưa có trong danh mục của IVI.";
        break;
    }
    return d;
}

Summary summary(int kind, int ecu, uint32_t dtc, int pos, bool active, int percent, bool otaSuccess,
                const std::string& version, const std::string& message)
{
    Summary s;
    char b[96];
    switch (kind) {
    case KindDtc: {
        DtcInfo d = dtcInfo(ecu, dtc, pos);
        s.title = d.name + " — " + d.location;
        s.subtitle = dtcText(dtc) + (active ? " · Đang lỗi" : " · Đã hết");
        s.severity = active ? SevError : SevInfo;
        break;
    }
    case KindBattery:
        std::snprintf(b, sizeof b, "Pin yếu (%d%%)", percent);
        s.title = b;
        s.subtitle = active ? "Hãy sạc pin" : "Pin đã ổn / đang sạc";
        s.severity = active ? SevWarning : SevInfo;
        break;
    case KindOta:
        std::snprintf(b, sizeof b, "Cập nhật MCU%d %s", ecu, otaSuccess ? "thành công" : "thất bại");
        s.title = b;
        s.subtitle = otaSuccess ? ("Phiên bản " + version) : message;
        s.severity = otaSuccess ? SevOk : SevError;
        break;
    case KindEcu:
        std::snprintf(b, sizeof b, "MCU%d mất kết nối", ecu);
        s.title = b;
        s.subtitle = active ? "Không nhận được dữ liệu CAN" : "Đã kết nối lại";
        s.severity = active ? SevError : SevInfo;
        break;
    default:
        s.title = "Thông báo";
        s.severity = SevInfo;
        break;
    }
    return s;
}

static bool hexBytes(const std::string& hex, uint8_t* out, size_t n)
{
    if (hex.size() != n * 2) return false;
    for (size_t i = 0; i < n; ++i) {
        unsigned v;
        if (std::sscanf(hex.substr(i * 2, 2).c_str(), "%2x", &v) != 1) return false;
        out[i] = uint8_t(v);
    }
    return true;
}

std::vector<std::pair<std::string, std::string> > decodeFreezeFrame(int ecu, const std::string& hex)
{
    std::vector<std::pair<std::string, std::string> > r;
    uint8_t f[12];
    if (!hexBytes(hex, f, 12)) return r;
    char b[64];
    if (ecu == 2) {
        unsigned mv = (f[0] << 8) | f[1];
        int ma = int16_t((f[2] << 8) | f[3]);
        unsigned mw = (f[4] << 8) | f[5];
        unsigned up = (unsigned(f[6]) << 24) | (unsigned(f[7]) << 16) | (unsigned(f[8]) << 8) | f[9];
        std::snprintf(b, sizeof b, "%.2f V · %d mA · %u mW", mv / 1000.0, ma, mw);
        r.push_back(std::make_pair(std::string("Pin lúc lỗi"), std::string(b)));
        std::snprintf(b, sizeof b, "%u s", up);
        r.push_back(std::make_pair(std::string("ECU đã chạy"), std::string(b)));
    } else {
        for (int i = 0; i < 2; ++i) {
            const uint8_t* p = &f[i * 6];
            int t = int16_t((p[0] << 8) | p[1]);
            unsigned pa = (unsigned(p[2]) << 24) | (unsigned(p[3]) << 16) | (unsigned(p[4]) << 8) | p[5];
            if (pa == 0xFFFFFFFFu || pa == 0) std::snprintf(b, sizeof b, "không có dữ liệu");
            else std::snprintf(b, sizeof b, "%.2f °C · %.2f kPa", t / 100.0, pa / 1000.0);
            r.push_back(std::make_pair(std::string(i == 0 ? "Cảm biến #1 lúc lỗi" : "Cảm biến #2 lúc lỗi"), std::string(b)));
        }
    }
    return r;
}

} // namespace NotificationText
