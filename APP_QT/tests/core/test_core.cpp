/* [TEST ONLY] Unit test of APP_QT/src/core (no Qt needed): make -C tests/core */
#include <cstdio>
#include <cstring>
#include "VehicleLogic.h"
#include "LinkProtocol.h"
#include "UpdateText.h"
#include "NotificationText.h"
using namespace VehicleLogic;
using namespace LinkProtocol;

static int pass = 0, fail = 0;
#define CHECK(c, m) do { if (c) { ++pass; printf("  [PASS] %s\n", m); } else { ++fail; printf("  [FAIL] %s (line %d)\n", m, __LINE__); } } while (0)

int main()
{
    printf("== APP_QT core ==\n");
    printf("-- battery\n");
    CHECK(batteryColor(true, 19, false) == BatteryRed && batteryColor(true, 0, false) == BatteryRed, "< 20 % -> red");
    CHECK(batteryColor(true, 20, false) == BatteryWhite && batteryColor(true, 90, false) == BatteryWhite, "20..90 % -> white");
    CHECK(batteryColor(true, 91, false) == BatteryGreen && batteryColor(true, 100, false) == BatteryGreen, "> 90 % -> green");
    CHECK(batteryColor(true, 5, true) == BatteryGreen && batteryColor(true, 50, true) == BatteryGreen, "charging -> green at any %");
    CHECK(batteryColor(false, 50, false) == BatteryUnknown, "not connected -> unknown");
    CHECK(batteryLow(true, 19, false) && !batteryLow(true, 20, false) && !batteryLow(true, 10, true) && !batteryLow(false, 5, false),
          "low battery only < 20 %, not charging, valid");

    printf("-- tires\n");
    CHECK(tireLevel(true, true, 94.9, 95, 99) == TireRed, "94.9 kPa < 95 -> red");
    CHECK(tireLevel(true, true, 95.0, 95, 99) == TireYellow && tireLevel(true, true, 98.9, 95, 99) == TireYellow, "95..99 -> yellow");
    CHECK(tireLevel(true, true, 99.0, 95, 99) == TireGood && tireLevel(true, true, 101.3, 95, 99) == TireGood, ">= 99 -> good");
    CHECK(tireLevel(false, true, 101, 95, 99) == TireUnknown && tireLevel(true, false, 101, 95, 99) == TireUnknown, "offline / invalid -> unknown");
    double r = 10, y = 200; sanitizeThresholds(r, y);
    CHECK(r == TIRE_KPA_MIN && y == TIRE_KPA_MAX, "thresholds clamped to 30..120 kPa");
    r = 100; y = 90; sanitizeThresholds(r, y);
    CHECK(r == 100 && y == 101, "yellow <= red -> yellow = red + 1");
    r = 120; y = 120; sanitizeThresholds(r, y);
    CHECK(r == 119 && y == 120, "red at the top -> red 119, yellow 120");
    double nan = 0.0 / 0.0; r = nan; y = nan; sanitizeThresholds(r, y);
    CHECK(r == TIRE_RED_DEFAULT && y == TIRE_YELLOW_DEFAULT, "NaN -> defaults 95 / 99");

    printf("-- mirrors (warning > lock blink > IR)\n");
    CHECK(mirrorLit(true, false, false, false), "IR obstacle alone -> lit (steady)");
    CHECK(!mirrorLit(false, false, false, true), "nothing -> off");
    CHECK(!mirrorLit(true, false, true, false) && mirrorLit(true, false, true, true), "warning blinking overrides IR");
    CHECK(!mirrorLit(true, true, false, false) && mirrorLit(false, true, false, true), "lock blink overrides IR");

    printf("-- serial link\n");
    CHECK(isEsp32Port(true, 0x10C4, 0xEA60), "CP2102 accepted");
    CHECK(!isEsp32Port(true, 0x0483, 0x374B) && !isEsp32Port(true, 0x1A86, 0x7523) && !isEsp32Port(false, 0x10C4, 0xEA60),
          "ST-Link / CH340 / port without ids refused");
    LineFramer f(16);
    std::vector<std::string> l = f.feed("{\"a\":1}\r\n{\"b\"", strlen("{\"a\":1}\r\n{\"b\""));
    CHECK(l.size() == 1 && l[0] == "{\"a\":1}" && f.pending() == 4, "CRLF stripped, partial line kept");
    l = f.feed(":2}\n\n", strlen(":2}\n\n"));
    CHECK(l.size() == 1 && l[0] == "{\"b\":2}", "line completed across reads, empty line skipped");
    std::string junk(40, 'x');
    l = f.feed(junk.c_str(), junk.size());
    CHECK(l.empty() && f.pending() <= 16 && f.droppedLines() == 1, "40 bytes without newline -> dropped, buffer bounded");
    l = f.feed("tail\n{\"c\":3}\n", strlen("tail\n{\"c\":3}\n"));
    CHECK(l.size() == 1 && l[0] == "{\"c\":3}", "rest of the oversized line discarded, next line OK");
    LinkWatchdog w(3000);
    CHECK(!w.connected(0), "no packet yet -> not connected");
    w.onValidPacket(1000);
    CHECK(w.connected(1000) && w.connected(4000) && !w.connected(4001), "connected for 3 s after the last packet");
    w.onValidPacket(0xFFFFFF00u);
    CHECK(w.connected(0x00000100u), "millis wrap handled");
    w.reset();
    CHECK(!w.connected(0xFFFFFF01u), "reset (port closed) -> not connected");
    printf("-- notification texts (phase 8)\n");
    {
        using namespace NotificationText;
        CHECK(dtcText(0x914216) == "B1142-16" && dtcText(0xC07388) == "U0073-88" && dtcText(0x921013) == "B1210-13", "DTC text");
        DtcInfo d = dtcInfo(1, 0x914216, 1);
        CHECK(d.name == "Áp suất lốp thấp" && d.location == "Lốp trước phải", "low pressure on tire FR");
        CHECK(dtcInfo(3, 0x911013, 2).location == "Lốp sau trái" && dtcInfo(3, 0x913098, -1).location == "Cụm lốp sau (MCU3)",
              "locations: tire / rear axle");
        CHECK(dtcInfo(2, 0xC07388, -1).location == "MCU2 (pin)" && dtcInfo(2, 0x923016, -1).name == "Điện áp pin thấp", "ECU2 DTCs");
        CHECK(dtcInfo(1, 0x123456, -1).name == "Mã lỗi P1234-56", "unknown DTC -> code shown");
        Summary s1 = summary(KindDtc, 1, 0x914216, 1, true, 0, false, "", "");
        CHECK(s1.title == "Áp suất lốp thấp — Lốp trước phải" && s1.subtitle == "B1142-16 · Đang lỗi" && s1.severity == SevError, "DTC summary active");
        CHECK(summary(KindDtc, 1, 0x914216, 1, false, 0, false, "", "").subtitle == "B1142-16 · Đã hết", "DTC summary healed");
        Summary s2 = summary(KindBattery, 0, 0, -1, true, 18, false, "", "");
        CHECK(s2.title == "Pin yếu (18%)" && s2.severity == SevWarning, "battery summary");
        Summary s3 = summary(KindOta, 1, 0, -1, false, 0, true, "1.0.1", "");
        CHECK(s3.title == "Cập nhật MCU1 thành công" && s3.subtitle == "Phiên bản 1.0.1" && s3.severity == SevOk, "OTA success");
        CHECK(summary(KindOta, 2, 0, -1, false, 0, false, "", "Erase failed").subtitle == "Erase failed", "OTA failure message");
        CHECK(summary(KindEcu, 3, 0, -1, true, 0, false, "", "").title == "MCU3 mất kết nối", "ECU lost");
        std::vector<std::pair<std::string, std::string> > ff = decodeFreezeFrame(1, "09CC000189AD09C40001869F");
        CHECK(ff.size() == 2 && ff[0].second == "25.08 °C · 100.78 kPa" && ff[1].second == "25.00 °C · 100.00 kPa", "freeze frame MCU1/3");
        ff = decodeFreezeFrame(2, "2C88007B026C0000007BFFFF");
        CHECK(ff.size() == 2 && ff[0].second == "11.40 V · 123 mA · 620 mW" && ff[1].second == "123 s", "freeze frame MCU2");
        ff = decodeFreezeFrame(2, "2580FF38012C0000007BFFFF");
        CHECK(ff.size() == 2 && ff[0].second == "9.60 V · -200 mA · 300 mW", "freeze frame MCU2 while charging (negative current)");
        CHECK(decodeFreezeFrame(1, "09CC").empty() && decodeFreezeFrame(1, "ZZCC000189AD09C40001869F").empty(), "bad freeze frame -> no rows");
        ff = decodeFreezeFrame(3, "FFFFFFFFFFFF09C40001869F");
        CHECK(ff.size() == 2 && ff[0].second == "không có dữ liệu", "sensor without value in the freeze frame");
    }
    printf("-- phase 9: updates / lock menu\n");
    {
        using namespace UpdateText;
        NotificationText::Summary o = offerSummary(1, "2.0.0", "1.4.2", "pending", "none", "");
        CHECK(o.title == "Có bản cập nhật MCU1 v2.0.0" && o.severity == NotificationText::SevWarning, "offer title, pending = warning");
        CHECK(offerSummary(1, "2.0.0", "1.4.2", "accepted", "ready", "").subtitle == "Đã tải xong · cập nhật khi tắt máy", "accepted + ready");
        CHECK(offerSummary(1, "2.0.0", "1.4.2", "accepted", "error", "Tải hoặc kiểm tra file thất bại").severity == NotificationText::SevError,
              "download error = error");
        CHECK(otaSummary(3, "restored", false, "1.4.2", "").subtitle == "Đã khôi phục bản 1.4.2", "restored text");
        CHECK(otaSummary(2, "service", false, "", "").title == "MCU2 cần bảo dưỡng", "service text");
        CHECK(otaSummary(2, "", true, "1.0.1", "").title == "Cập nhật MCU2 thành công", "phase 8 item without result");
        OfferActions a = offerActions("pending", "none", true, false);
        CHECK(a.accept && a.reject && !a.retry, "pending: accept + reject");
        a = offerActions("accepted", "error", true, false);
        CHECK(!a.accept && a.reject && a.retry, "accepted + error: reject + retry");
        a = offerActions("rejected", "none", true, false);
        CHECK(a.accept && !a.reject, "rejected: accept again possible");
        a = offerActions("pending", "none", false, false);
        CHECK(!a.accept && !a.reject && a.state == "Không kết nối với xe", "not connected: no buttons");
        a = offerActions("pending", "none", true, true);
        CHECK(!a.accept && !a.reject, "busy: no buttons");
        LockMenu m = lockMenu(true, "RUNNING", false, false, false);
        CHECK(m.lock && m.powerOff && !m.updateOff && !m.start, "running, no update: lock + off");
        m = lockMenu(true, "RUNNING", true, false, false);
        CHECK(m.updateOff && m.updateRestart && !m.updatesDisabled, "update ready: both update entries");
        m = lockMenu(true, "RUNNING", true, true, false);
        CHECK(m.updateOff && m.updatesDisabled && m.note == "Pin yếu – không thể cập nhật", "battery < 30 %: disabled + reason");
        m = lockMenu(true, "STOPPED", false, false, false);
        CHECK(m.start && !m.powerOff, "stopped: start");
        m = lockMenu(false, "RUNNING", true, false, false);
        CHECK(m.lock && !m.powerOff && !m.updateOff && !m.start && m.note == "Không kết nối với xe", "not connected: only the door lock");
        m = lockMenu(true, "RUNNING", true, false, true);
        CHECK(!m.lock && !m.powerOff && !m.updateOff, "busy: everything locked");
        CHECK(stepText("trial") == "Chạy thử 10 giây" && stepText("restoring") == "Khôi phục bản cũ" && stepText("xyz") == "xyz", "step names");
        CHECK(resultText("restored") == "Thất bại – đã khôi phục bản cũ" && resultText("none") == "Không cập nhật", "result lines");
    }

    printf("APP_QT-CORE: %d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
