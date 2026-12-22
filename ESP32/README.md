# ESP32 – Gateway của dự án Auto (PlatformIO, Arduino-ESP32, AUTOSAR phân lớp)

Gateway giữa 3 ECU STM32 (CAN 500 kbit/s) và người dùng:
- **UDS tester**: cập nhật firmware STM32 (OTA), đọc / xóa DTC, đọc version.
- **Time master**: trả giờ NTP (0x6F0) khi ECU lưu DTC.
- **Dữ liệu xe** (phase 7): pin % 3S + đang sạc (INA219), 4 lốp (BMP280), 2 gương (IR).
- **Thông báo** (phase 8): DTC (đọc tự động), pin yếu, MCU mất kết nối, kết quả OTA – 10 cái trong NVS.
- **Cập nhật do người dùng quyết định** (phase 9): đề xuất bản mới từ Supabase, chấp nhận / từ chối, nạp khi tắt máy / khởi động lại,
  sao lưu firmware đang chạy (UDS 0x23) và **tự khôi phục bản cũ** khi lỗi.
- **Nguồn ECU**: relay GPIO26, trạng thái xe RUNNING / STOPPED.
- **IVI**: app Qt qua USB-Serial JSON (protocol v2) + HTTP cho web dashboard; setting của app lưu trong NVS.
- **Firmware Manager**: tải file từ Supabase vào SPIFFS.

## 1. Build & nạp

```bash
cp lib/Config/src/Gw_Secrets.example.h lib/Config/src/Gw_Secrets.h   # điền Wi-Fi + Supabase (file này không commit)
pio run -t upload
pio device monitor            # 115200; JSON line = dữ liệu cho Qt, còn lại là log
```
Chân, ngưỡng, gán lốp / gương: `lib/Config/src/Gw_Cfg.h`. Không cần Wi-Fi để chạy phần CAN và app Qt.
**Đóng monitor trước khi chạy app Qt** (cùng 1 cổng serial).

## 2. Cấu trúc

| Thư mục | Lớp AUTOSAR | Nội dung |
|---|---|---|
| `src/main.cpp` | – | `setup()` → `EcuM_Init()`, `loop()` → `EcuM_MainFunction()` |
| `lib/Common`, `lib/Config` | – | kiểu chuẩn, SchM; cấu hình (`Gw_Cfg.h`, `CanIf_Cfg`, `Com_Cfg`) |
| `lib/Mcal` | MCAL | Can (TWAI), Dio, Port, Gpt |
| `lib/EcuAbstraction` | ECU Abstraction | CanIf, IoHwAb (relay) |
| `lib/Services` | Services | Com, StbM, TimeSync*, EcuM |
| `lib/Cdd` | CDD | DiagTester (ISO-TP + UDS client, OTA, DTC) |
| `lib/Rte` | RTE | Rte tĩnh, SchM |
| `lib/Swc` | SWC | OtaManager, DiagManager, PowerManager, IviGateway, VehicleData, Notification, **UpdateManager** |
| `lib/Infra` | ngoài AUTOSAR | Wi-Fi, WebHost, SPIFFS, Supabase, FirmwareStore, **SettingsStore** |
| `test/host` | test | kiểm cú pháp toàn bộ code + unit test (không cần ESP32 SDK) |

## 3. Tài liệu
| File | Nội dung |
|---|---|
| `docs/ARCHITECTURE.md` | Lớp, luồng dữ liệu, task, chỗ đơn giản hóa so với AUTOSAR |
| `docs/GATEWAY_API.md` | HTTP API + protocol Serial v2 cho Qt (`vehicle`, `settings`, `hello`…) |
| `docs/STM32_OTA.md` | Phần cứng CAN, trình tự UDS OTA, **kế hoạch phase 9** (chấp nhận/từ chối, rollback) |
| `docs/HUONG_DAN_TEST.md` | Test trên board |
| `docs/LEGACY_FIRMWARE_MANAGER.md` | README cũ của project `Final` (tham khảo) |
| `../STM32/docs/80_CAN_UDS_CONTRACT.md` | Contract CAN / UDS chung với STM32 |

## 4. Test trên PC
```bash
make -C test/host                              # check 46 file + unit test VehicleData / Notification / Update logic
make -C ../STM32/Test_Host/cosim               # code ESP32 thật chạy ghép code STM32 thật (3 ECU)
```

## 5. Thay đổi phase 7
- `Swc_VehicleData` (+ `VehicleData_Logic`): pin %, sạc, lốp, gương. Cấu hình trong `Gw_Cfg.h`.
- Protocol Qt v2: `hello`, `settings`, `vehicle` (250 ms), `setSettings`; dòng nhận tối đa 2300 byte; RX buffer 4 KB.
- Setting app Qt lưu NVS (`SettingsStore`, ghi sau 1 s không đổi). HTTP `GET /api/vehicle`, `GET /api/settings`.
- Wi-Fi không chặn khởi động; mDNS bật khi có mạng; IP gửi lên Qt khi đổi.
- Sửa lỗi `FirmwareDownloader`: file tải dạng chunked (size −1) bị báo "không đủ dung lượng".
- Web dashboard chuyển sang `../WEBSITE`.

## 6. Thay đổi phase 8
- `Swc_Notification` + `Notification_Logic` (thông báo, NVS "ivi"/"notif"); `SettingsStore` thêm blob.
- `StbM`: giờ PC từ Qt (`setTime`) khi chưa có NTP → DTC / thông báo có giờ cả khi không Wi-Fi.
- Protocol: `notifications`, `notifRead`, `notifReadAll`, `notifDelete`, `setTime`; `tires[].lowDtc`; `system.timeSource`.
- HTTP `GET /api/notifications`; `POST /api/dtc/clear` xóa luôn thông báo DTC.

## 7. Thay đổi phase 9
- `Swc_UpdateManager` + `Update_Logic` (chính sách thử lại / chạy thử / khôi phục), `DiagTester_Backup` (0x23), ép boot window trong `OtaFlasher`.
- Infra: `UpdateCatalog`, `InfraApi`; `SupabasePoller` chỉ đọc danh mục (bỏ tự tải theo `flag`); `FirmwareDownloader::downloadTo`; `FirmwareStore` ghi / đổi tên.
- **`partitions.csv`: SPIFFS 2.06 MB, bỏ `app1`** → lần nạp đầu SPIFFS bị format.
- Protocol: `updates`, `powerSeq`, `updateDecision`, `updateRetry`, `powerAction`; HTTP `GET /api/updates`.
- `EcuM_Reset`; vòng `loop()` không còn gọi Supabase (chạy trong task `swc-upd`).
