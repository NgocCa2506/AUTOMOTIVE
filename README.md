# Dự án Auto – Demo hệ thống điện tử ô tô

3 ECU STM32 (AUTOSAR Classic, viết thanh ghi) nối CAN với 1 ESP32 gateway; app Qt (IVI) trên Ubuntu và
web dashboard (Supabase) để giám sát, chẩn đoán và cập nhật firmware.

```
 [WEBSITE] --HTTP--+                                   +-- MCU1: 2 BMP280 (lốp trước) + IR (gương trái)
 (Supabase)        |                                   |
                [ESP32 gateway] ==== CAN 500 kbit/s ===+-- MCU2: INA219 (pin 3S)
 [APP_QT] --USB----+  UDS tester, time, relay, NVS     |
 (Ubuntu, CP2102)                                      +-- MCU3: 2 BMP280 (lốp sau) + IR (gương phải)
```

## Folder

| Folder       | Nội dung                                                        | Build / chạy                                     | Tài liệu                                                                  |
| ------------ | ---------------------------------------------------------------- | ------------------------------------------------- | --------------------------------------------------------------------------- |
| `STM32/`   | Bootloader 16 KB + App AUTOSAR 44 KB cho 3 ECU, DTC, OTA qua UDS | `make ECU=1 flash` (arm-none-eabi-gcc, ST-Link) | `STM32/README.md`, **`STM32/docs/` = contract hệ thống 00–80** |
| `ESP32/`   | Gateway AUTOSAR phân lớp (PlatformIO)                          | `pio run -t upload`                             | `ESP32/README.md`, `ESP32/docs/`                                        |
| `APP_QT/`  | IVI Qt 5.12 / QML                                                | `qmake && make && ./smartuidesign`              | `APP_QT/README.md`, `APP_QT/docs/`                                      |
| `WEBSITE/` | Web dashboard Firmware Manager                                   | `python3 -m http.server`                        | `WEBSITE/README.md`                                                       |

Tiến độ và trạng thái từng phase: **`PROGRESS.md`**.

## Test trên PC (không cần board)

```bash
./run_all_tests.sh
```

Chạy: test STM32 (3 ECU), co-simulation code ESP32 thật ↔ code STM32 thật, kiểm cú pháp + unit test ESP32,
unit test logic Qt, kiểm C++ Qt bằng mock, lint QML, kiểm JS của website. Cần gcc, g++, python3, node.
Phần **chưa** kiểm được trên PC: build ARM, build PlatformIO, build Qt thật, chạy trên board → test case thực tế ở phase 10.

## Quy ước chung

- CAN ID, UDS, frame: `STM32/docs/80_CAN_UDS_CONTRACT.md` (STM32 và ESP32 cùng bám file này).
- Protocol ESP32 ↔ Qt / HTTP: `ESP32/docs/GATEWAY_API.md`.
- Bí mật (Wi-Fi, Supabase secret key) chỉ ở `ESP32/lib/Config/src/Gw_Secrets.h` (không commit, không có trong zip).
- Mỗi thay đổi so với contract được ghi trong `.md` của dự án tương ứng (không tạo file quyết định riêng).

## Quyết định đã chốt (tóm tắt, chi tiết theo link)

| Chủ đề                        | Tóm tắt                                                                                                                                                                                            | Chi tiết                                                                                  |
| -------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------ |
| Pin                              | 3S Li-ion, % theo đường cong; < 20 % đỏ + pin yếu, > 90 % xanh, sạc xanh; thấp áp DTC < 9.6 V                                                                                               | `APP_QT/docs/VEHICLE_DATA.md`, `STM32/docs/50…`                                       |
| Lốp                             | 4 BMP280 → 4 bánh, kPa thật, đỏ < 95 / vàng < 99 (chỉnh được), lỗi → nháy                                                                                                               | `APP_QT/docs/VEHICLE_DATA.md`                                                            |
| Gương                          | IR MCU1 trái / MCU3 phải; cảnh báo > khóa/mở > IR                                                                                                                                              | `APP_QT/docs/VEHICLE_DATA.md`                                                            |
| Setting                          | Lưu toàn bộ trong NVS ESP32, có hiệu lực ngay; không có ESP32 → mặc định                                                                                                                 | `APP_QT/docs/SETTINGS.md`                                                                |
| Thông báo (phase 8, đã làm) | List + chi tiết, 10 cái trong ESP32, đã đọc, xóa lỗi; DTC áp suất lốp < 95 kPa; giờ PC khi không có Wi-Fi                                                                              | `APP_QT/docs/NOTIFICATIONS.md`, `ESP32/docs/GATEWAY_API.md` §2.4, `STM32/docs/50…` |
| OTA (phase 9, đã làm)         | Chấp nhận / từ chối + xác nhận, menu ổ khóa, nạp khi tắt máy / khởi động lại, sao lưu 0x23, thử lại 2 lần, chạy thử 10 s, khôi phục bản cũ, boot window 100 ms, pin ≥ 30 % | `ESP32/docs/STM32_OTA.md`, `APP_QT/docs/UPDATES.md`, `WEBSITE/README.md`             |
