# APP_QT – IVI (Qt 5.12 / QML) của dự án Auto

App màn hình xe chạy trên **Ubuntu**, nhận dữ liệu thật từ ESP32 gateway qua **USB-Serial** (CP2102):
pin %, 4 lốp, 2 gương, trạng thái khóa / đèn / cảnh báo, setting lưu trong xe, thông báo (lỗi cảm biến, pin yếu…).
Giao diện gốc (Smart UI / Ramon): `docs/UI_ORIGINAL_README.md`.

## 1. Build & chạy (Ubuntu)

```bash
# 1 lần: quyền mở cổng serial (đăng xuất / đăng nhập lại sau lệnh này)
sudo usermod -aG dialout $USER

# build (Qt 5.12.2, module serialport + webview)
~/Qt5.12.2/5.12.2/gcc_64/bin/qmake smartuidesign.pro
make -j$(nproc)
./run_smartuidesign_safe.sh            # hoặc ./smartuidesign
```

- Cắm ESP32 (CP2102, VID:PID `10C4:EA60`) lúc nào cũng được: app dò lại mỗi 2 s.
- Nhiều cổng / chip khác: `SMARTUI_ESP32_PORT=ttyUSB1 ./smartuidesign`.
- Kiểm tra cổng: `ls -l /dev/ttyUSB*`, `lsusb | grep 10c4`.
- Thời tiết online (tùy chọn): `SMARTUI_ENABLE_NETWORK=1`. Google Maps: `docs/GOOGLE_MAPS_SETUP.md`.

## 2. Cấu trúc

| Đường dẫn | Nội dung |
|---|---|
| `src/esp32controller.*` | Link serial: chọn cổng CP2102, nhả DTR/RTS, `sync` lặp lại, watchdog 3 s, protocol v2 |
| `src/vehicledatacontroller.*` | `vehicleData` trong QML: pin, lốp, gương, ngưỡng lốp |
| `src/settingssync.*` | Đồng bộ **toàn bộ setting** với NVS của ESP32 |
| `src/updatecontroller.*` | `updateCenter` trong QML: đề xuất cập nhật, menu ổ khóa, tiến trình, tự khởi động lại (phase 9) |
| `src/notificationcontroller.*` | `notificationCenter` trong QML: danh sách thông báo, chi tiết, xóa lỗi (phase 8) |
| `src/core/` | Logic C++ thuần (màu pin, mức lốp, ưu tiên gương, khung dòng, watchdog, lọc cổng) – test được không cần Qt |
| `src/appbackend.*`, `climate…`, `quicksettings…`, `media…`, `vehicle…` | Controller gốc (setting không còn lưu QSettings) |
| `qml/App/Screens/ControlPage.qml` | Trang xe: dot lốp, gương, pin, "Không kết nối với xe" |
| `qml/App/Components/LockMenu.qml`, `UpdateProgressOverlay.qml`, `MenuButton.qml` | Menu ổ khóa, màn tiến trình cập nhật (phase 9) |
| `qml/App/Components/VehicleNotifications.qml` | Thẻ thông báo: tóm tắt → danh sách → chi tiết (phase 8) |
| `qml/App/Components/RamonVehiclePartPanel.qml`, `RamonTirePressureInfo.qml` | Bảng 4 lốp khi bấm vào bánh |
| `qml/App/Components/SettingsView.qml` | Thêm 2 thanh ngưỡng lốp |
| `tests/` | `core` (unit test), `qtmock` (kiểm cú pháp C++ không cần Qt), `qml_lint.py` |
| `docs/` | `VEHICLE_DATA.md`, `SETTINGS.md`, `NOTIFICATIONS.md`, `UPDATES.md`, `UI_ORIGINAL_README.md` |

## 3. Test trên PC (không cần Qt)

```bash
make -C tests/core            # 63 case: màu pin, mức lốp, ưu tiên gương, LineFramer, watchdog, lọc CP2102, text thông báo, freeze frame
tests/qtmock/check.sh         # g++ -fsyntax-only các file C++ mới với mock Qt 5.12
python3 tests/qml_lint.py     # cân ngoặc / chuỗi của 83 file QML
```
Build thật bằng qmake vẫn là bước bắt buộc trên Ubuntu (Copilot không có Qt để build).

## 4. Thay đổi phase 7

| # | Thay đổi |
|---|---|
| 1 | **Sửa lỗi**: `ramonControl.warningMirrorAnimation` (id, không phải property) → gương không nháy khi ESP32 gửi `warn:true` |
| 2 | **Sửa lỗi**: mở cổng làm ESP32 tự reset (DTR/RTS) → mất `sync`. Nhả DTR/RTS + gửi lại `sync` mỗi 2 s tới khi có trả lời; ESP32 gửi `hello` sau boot |
| 3 | **Sửa lỗi**: dò cổng theo chữ "usb" → mở nhầm ST-Link. Giờ chỉ CP2102 `10C4:EA60` (hoặc `SMARTUI_ESP32_PORT`) |
| 4 | **Sửa lỗi**: "Connected" chỉ là cổng mở. Giờ = nhận JSON hợp lệ trong 3 s; không có → "Không kết nối với xe" |
| 5 | **Sửa lỗi**: mặc định mở `ttyUSB0` khi không thấy cổng → bỏ, chỉ dò lại |
| 6 | **Sửa lỗi**: buffer nhận không giới hạn → `LineFramer` 8 KB/dòng |
| 7 | **Sửa lỗi**: dò `warn` bằng `indexOf` → parse JSON (`esp32.warnState`) |
| 8 | Pin %, màu, "Đang sạc", "Pin yếu" (`docs/VEHICLE_DATA.md`) |
| 9 | 4 lốp: màu theo ngưỡng, nháy khi lỗi cảm biến, bảng chi tiết kPa / °C / ECU; widget Home cũng dùng dữ liệu thật |
| 10 | Gương trái / phải sáng theo IR, ưu tiên cảnh báo > khóa/mở > IR |
| 11 | Setting lưu trong ESP32 (`docs/SETTINGS.md`); thêm ngưỡng lốp vào Settings |
| 12 | Bỏ `esp32_firmware/esp32_smartui.ino` (sketch cũ, thay bằng `../ESP32`), bỏ file build / binary khỏi bản giao |

## 5. Thay đổi phase 8

| # | Thay đổi |
|---|---|
| 1 | Thẻ thông báo thật (tóm tắt → danh sách → chi tiết) thay phần giả lập "Sensor Error — Rear Left Tire" (`docs/NOTIFICATIONS.md`) |
| 2 | Xóa lỗi từ trang chi tiết (xác nhận 2 lần), đánh dấu đã đọc / đọc hết, xóa thông báo |
| 3 | Bánh nháy cả khi DTC áp suất thấp; bảng lốp ghi "Áp suất thấp (DTC)" |
| 4 | Gửi giờ PC cho ESP32 (`setTime`) |
| 5 | Trang Notifications ở thanh bên hiện thêm thông báo xe |

## 6. Thay đổi phase 9

| # | Thay đổi |
|---|---|
| 1 | **Bấm ổ khóa mở menu** (Khóa/Mở cửa, Tắt máy, Khởi động xe, Cập nhật và tắt máy, Cập nhật và khởi động lại) – `docs/UPDATES.md` |
| 2 | Thông báo "Có bản cập nhật" với Chấp nhận / Từ chối / Tải lại, xác nhận "Có / Không" |
| 3 | Màn tiến trình phủ toàn app, kết quả từng ECU; app tự khởi động lại khi "Cập nhật và khởi động lại" |
| 4 | Kết quả OTA 4 mức trong danh sách thông báo (thành công / đã khôi phục / bản cũ vẫn chạy / cần bảo dưỡng) |
| 5 | Context property mới `updateCenter`; file mới `src/core/UpdateText.*`, `src/updatecontroller.*`, 3 file QML |
