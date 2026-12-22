# PROGRESS – Dự án Auto

> Mở chat mới: "Tiếp tục dự án Auto. Đọc README.md, PROGRESS.md và STM32/docs/README_SYSTEM_DOCS.md trong zip mới nhất, rồi làm tiếp phase kế."
> Xưng hô: mày – tao, thêm icon cho vui. User: Ca. Cập nhật: phase 9 đã giao (`Auto_Phase9.zip` = 4 folder STM32, ESP32, WEBSITE, APP_QT).

## 1. Các phase

| Phase | Nội dung | Trạng thái |
|---|---|---|
| 1 | STM32: Makefile, startup, linker, register map, Mcu, Port, Dio, Gpt, Wdg, Can | 📦 giao, chưa test board |
| 2 | STM32: CanIf, CanTp, PduR, Dcm (10, 11, 22, 3E) | 📦 giao, chưa test board |
| 3 | STM32: Fls, Crc, BootIf, Bootloader (31/34/36/37), OTA Flag, App Header, ota_pack.py | 📦 giao, chưa test board |
| 4 | STM32: Spi, Cdd_Bmp280, Cdd_Ina219, IoHwAb, Com, Rte, Swc_Sensor | 📦 giao, chưa test board |
| 5 | STM32: Dem, NvM, MemIf, Fee, 19/14, time request 0x6F0, LED 4 Hz | 📦 giao, chưa test board |
| 6 | ESP32 viết lại theo AUTOSAR (UDS OTA, DTC, 0x6F0, relay, HTTP, Qt serial) | 📦 giao, co-sim pass |
| 7 | Gom 4 folder + README; sửa 7 lỗi Qt + lỗi ESP32 khởi động trễ; protocol Qt v2; setting NVS; pin %, sạc; 4 lốp; gương IR; STM32 thấp áp 9.6 V | 📦 giao |
| 8 | Thông báo list + chi tiết (DTC đang lỗi / đã hết, áp suất thấp, pin yếu, MCU mất kết nối, OTA), 10 cái NVS, đã đọc, xóa lỗi; STM32 DTC áp suất lốp (6 DTC MCU1/3); giờ PC cho ESP32 | 📦 giao |
| **9** | OTA do người dùng quyết định: Supabase `ecu`/`version`/`hidden`, chấp nhận / từ chối + xác nhận, menu ổ khóa, nạp khi tắt máy / khởi động lại, UDS 0x23 sao lưu, thử lại + chạy thử + khôi phục bản cũ, boot window bootloader, SPIFFS 2 MB, web admin | 📦 **giao**, test PC pass, chưa build Qt / PlatformIO / ARM, chưa test board |
| 10 | ~50 test case trên board + app thật | ⬜ |

## 2. Trạng thái kiểm chứng (phase 9)
`./run_all_tests.sh`:
- STM32: check biên dịch 3 ECU × boot / app / self-test / tester, 0 lỗi 0 warning; host: sensor 37/19/37, DTC 54×3 (thêm 0x23), app self-test 11/10/11, boot 39×3.
- Co-sim ESP32 ↔ STM32: boot 24×3, **update 28×3** (sao lưu 0x23, cập nhật, thử lại, khôi phục, boot window, cần bảo dưỡng → phục hồi), app 42/40/42.
- ESP32: check 46 file 0 lỗi 0 warning; VehicleData 19, Update 26, Notification 38.
- APP_QT: core 63 case; C++ mock check 0 lỗi; QML lint 83 file.
- WEBSITE: 7 script JS + 12 case hàm upload.
- Cài lỗi cố ý phase 9: 10 (ESP32, STM32 bootloader + 0x23, Qt, web) → đều bị bắt.
- **Phát hiện nhờ co-sim**: App mới treo thì không về được bootloader → thêm **boot window 100 ms** (bootloader) + ngắt relay (ESP32).
- **Chưa làm được ở môi trường Copilot**: build ARM, PlatformIO, qmake; chạy board. Ca build và gửi log.

## 3. Việc của Ca sau phase 7 (khi tiện, không bắt buộc trước phase 8)
- Tạo `ESP32/lib/Config/src/Gw_Secrets.h`; **đổi Supabase secret key** (key cũ đã từng nằm trong git).
- Ubuntu: `sudo usermod -aG dialout $USER`.
- Chạy `WEBSITE/supabase_phase9.sql` trên Supabase.
- Up zip mới nhất vào project trước khi gõ "tiếp".

## 4. Quyết định qua các phase
### Phase 5 (dùng giá trị đề xuất, Ca nói "làm phase 5 đi")
- CAN ID theo `80` (chưa xác nhận trùng ESP32 hay không).
- Ngưỡng 40 °C / 500 mA / 3.0 V có hysteresis; IR không sinh DTC.
- Freeze frame lần đầu + timestamp đầu/cuối (docs v2, khác docs v1).
- Dem ghi flash trong Dem_MainFunction (không ghi trong ngữ cảnh nhận CAN).
- `make flash` giữ DTC; thêm `make erase-dtc`.

### Phase 6
- ESP32 theo UDS của STM32; bỏ giao thức 0x321/0x322, dây NRST GPIO25, project CubeIDE cũ.
- ESP32 chia lớp AUTOSAR; phần Wi-Fi/web/Supabase là Infra ngoài AUTOSAR; tester là CDD (AUTOSAR không có tester).
- Relay GPIO26 (1 relay cho 3 ECU). Qt giữ USB-Serial JSON, có thêm HTTP.
- File OTA trên Supabase = `ota_mcuN_vX.Y.Z.bin`, version kiểu `mcu1-1.0.1`.
- Secrets ở `lib/Config/src/Gw_Secrets.h` – **Ca nên đổi Supabase secret key** (key cũ đã nằm trong git).

### Phase 9 (thêm ngoài phần đã chốt)
- Boot window 100 ms trong bootloader + ESP32 ngắt relay để cứu App treo (không có thì rollback không làm được).
- App mới nạp xong mà không chạy → không thử lại cùng file, khôi phục luôn.
- Chưa có bản sao lưu → không cho cập nhật ECU đó. Từ chối chỉ nhớ trong RAM (nhắc lại sau khởi động).
- SPIFFS 2.06 MB (bỏ `app1` của ESP32). Đường cập nhật tay từ web dashboard vẫn giữ (không có rollback).

### Phase 7–9
Xem bảng "Quyết định đã chốt" trong `README.md` và link tới `.md` của từng dự án.
