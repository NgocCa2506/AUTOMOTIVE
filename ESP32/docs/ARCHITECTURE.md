# ESP32 Gateway – Kiến trúc AUTOSAR Classic (phân lớp)

ESP32 đóng 2 vai: **gateway / diagnostic tester** trên CAN và **cổng kết nối** (Wi-Fi, web, IVI).
Phần nói chuyện với mạng xe được chia lớp theo AUTOSAR Classic giống 3 ECU STM32;
phần kết nối (Wi-Fi, HTTP, Supabase, SPIFFS) nằm ngoài AUTOSAR, gom vào `lib/Infra`.

## 1. Sơ đồ lớp

```
+-----------------------------------------------------------------------------------+
| SWC   Swc_OtaManager | Swc_DiagManager | Swc_PowerManager | Swc_IviGateway |       |
|       Swc_VehicleData (phase 7) | Swc_Notification (phase 8) | Swc_UpdateManager (9)|
+-----------------------------------------------------------------------------------+
| RTE   Rte_Read_* / Rte_Call_*  (lib/Rte)                    SchM (exclusive areas) |
+-------------------------------------------+-------------------+-------------------+
| Services   Com | StbM | TimeSync* | EcuM  | CDD               | Infra (non-AUTOSAR)|
+-------------------------------------------+ Cdd_DiagTester*   | WebHost  WiFi      |
| ECU Abstr. CanIf | IoHwAb                 | (ISO-TP + UDS     | SPIFFS  FileManager|
+-------------------------------------------+  client, OTA)     | FirmwareStore      |
| MCAL       Can (TWAI) | Dio | Port | Gpt* |                   | Supabase, Download |
+-------------------------------------------+-------------------+-------------------+
| ESP32 Arduino core / ESP-IDF / FreeRTOS                                            |
+-----------------------------------------------------------------------------------+
  * project-specific
```

## 2. Thư mục

| Thư mục | Lớp | Module |
|---|---|---|
| `src/main.cpp` | – | `setup()` → `EcuM_Init()`, `loop()` → `EcuM_MainFunction()` |
| `lib/Common` | – | `Std_Types.h`, `ComStack_Types.h`, `SchM.h` |
| `lib/Config` | cấu hình | `Gw_Cfg.h` (pin, mạng, timing), `CanIf_Cfg`, `Com_Cfg`, `Dio_Cfg`, `Gw_Secrets.h` (gitignore) |
| `lib/Mcal` | MCAL | `Can` (TWAI 500 kbit/s), `Dio`, `Port`, `Gpt`* |
| `lib/EcuAbstraction` | ECU Abstraction | `CanIf` (định tuyến theo CAN ID), `IoHwAb` (relay nguồn ECU) |
| `lib/Services` | Services | `Com` (RX I-PDU / signal), `StbM` (giờ NTP, phase 8: + giờ PC từ Qt), `TimeSync`* (trả 0x6F0), `EcuM` |
| `lib/Cdd` | CDD | `DiagTester_*` (ISO-TP, UDS, OtaImage, OtaFlasher + ép boot window, **Backup 0x23**, DTC/Info – C++ thuần, test trên PC), `Cdd_DiagTester` (gắn với CanIf + FreeRTOS) |
| `lib/Rte` | RTE | `Rte.h/.cpp` (tĩnh), `Rte_Types.h`, `SchM.cpp` |
| `lib/Swc` | SWC | `Swc_OtaManager`, `Swc_DiagManager`, `Swc_PowerManager`, `Swc_IviGateway` (+ `_Http`, `_Serial`, `_Json`, `_Settings`), **`Swc_VehicleData`** + `VehicleData_Logic`, **`Swc_Notification`** + `Notification_Logic`, **`Swc_UpdateManager`** + `Update_Logic` (C++ thuần, test trên PC) |
| `lib/Infra` | ngoài AUTOSAR | `WebHost`, `WiFiManager`, `SPIFFSManager`, `FileManager`, `FirmwareStore`, `FirmwareDownloader`, `SupabasePoller`, **`SettingsStore`** (NVS setting của Qt), **`UpdateCatalog`**, **`InfraApi`** (phase 9) |
| `../WEBSITE/` | – | Web dashboard (folder riêng, chạy trên PC, không nạp vào ESP32) |
| `test/host/` | – | Kiểm tra cú pháp toàn bộ code với stub Arduino + ArduinoJson thật, unit test `VehicleData_Logic` |
| `docs/` | – | tài liệu |

## 3. Luồng dữ liệu

| Luồng | Đường đi |
|---|---|
| Frame sensor 0x1n0/0x1n1/0x1nF | TWAI → `Can_MainFunction_Read` → `CanIf_RxIndication` → `Com_RxIndication` → `Rte_Read_Com_*` → `Swc_IviGateway` |
| Xin giờ 0x6F1..3 | `CanIf` → `TimeSync_RxIndication` → `StbM_GetCurrentTime` → `CanIf_Transmit(0x6F0)` (trong task BSW, < 100 ms) |
| UDS (OTA, DTC, info) | SWC → `Rte_Call_DiagTester_Lock/GetLink` → `DiagTester::Uds` → `CanIf_Transmit(0x7E0..)`; trả lời 0x7E8.. → `CanIf` → `Cdd_DiagTester_RxIndication` → hàng đợi |
| Nguồn ECU | `Swc_PowerManager` → `Rte_Call_IoHwAb_SetEcuPower` → `IoHwAb` → `Dio` (GPIO26) |
| File OTA | `Swc_OtaManager` → `Rte_Call_FirmwareStore_Open` → `Infra/FirmwareStore` (SPIFFS) |
| IVI | Qt ↔ USB-Serial JSON / dashboard ↔ HTTP → `Swc_IviGateway` → chỉ gọi `Rte_*` |
| Pin / lốp / gương (phase 7) | `Rte_Read_Com_*` → `Swc_VehicleData` (mỗi 100 ms) → `Rte_Read_VehicleData_State` → `Swc_IviGateway` → `{"type":"vehicle"}` mỗi 250 ms |
| Cập nhật (phase 9) | task `swc-upd`: `Rte_Call_Catalog_*` (Supabase) → đề xuất → `Rte_Call_Notification_Post*` (hàng đợi, áp dụng ở loop task) · backup: `Rte_Call_DiagTester_*` + `DiagTester::readFirmware` → `Rte_Call_FirmwareStore_BeginWrite` · chuỗi: `Update_Logic::updateEcu` → `OtaFlasher` (+ `Rte_Call_IoHwAb_SetEcuPower` để ép boot window) |
| Thông báo (phase 8) | `Rte_Read_Com_EcuStatus` đổi → `Swc_Notification` → `Rte_Call_DiagManager_ReadDtcs` (UDS 19) → `Notification_Logic` → `Rte_Call_NotifStore_Save` (NVS); `Swc_IviGateway` đẩy `{"type":"notifications"}` khi revision đổi |
| Setting Qt (phase 7) | `{"cmd":"setSettings"}` → `Swc_IviGateway_Settings` (RAM, có hiệu lực ngay) → 1 s sau → `Rte_Call_SettingsStore_Save` → NVS |

Quy tắc: **SWC chỉ gọi `Rte_*`**, không include header BSW (MCAL / CanIf / Com / Infra). Cấu hình CAN ID nằm hết trong `lib/Config`.
Ngoại lệ có chủ đích: `Swc_OtaManager` / `Swc_DiagManager` dùng các lớp thuật toán của CDD (`DiagTester::Uds`, `OtaFlasher`, …)
trên kênh lấy qua `Rte_Call_DiagTester_GetLink()` (giống SWC gọi thư viện); `Swc_IviGateway` dùng WebServer / Serial
làm transport (ngoài AUTOSAR).

## 4. Task (FreeRTOS)

| Task | Core / prio | Chạy |
|---|---|---|
| `bsw` | 1 / 5 | `Can_MainFunction_Read` (chờ 10 ms) → CanIf → Com / CDD / TimeSync; `Can_MainFunction_BusOff` mỗi 200 ms |
| `swc-ota` | 1 / 2 | tạo khi cập nhật tay từ web dashboard, chạy `OtaFlasher` |
| `swc-upd` | 1 / 2 | **phase 9** `Swc_UpdateManager`: Supabase 30 s, tải file, backup 0x23, chuỗi cập nhật, phục hồi (stack 12 KB, HTTPS) |
| `loopTask` (Arduino) | 1 / 1 | `Rte_MainFunction` (Swc_VehicleData, IVI serial), `WebHost`, Supabase poller. **Phase 7**: Wi-Fi không còn chặn `setup()`; mDNS bật trong `EcuM_MainFunction` khi có Wi-Fi |

Dữ liệu chung giữa task: `SchM_Enter/Exit` (spinlock) cho Com, TimeSync, SWC; mutex cho phiên UDS (1 phiên tại một thời điểm).

## 5. Đơn giản hóa so với AUTOSAR (ghi rõ trong báo cáo)

| Module | Đơn giản hóa |
|---|---|
| Can | 1 HTH, đọc bằng polling trong task BSW; TWAI truy cập qua driver ESP-IDF (không có tài liệu thanh ghi như bxCAN) |
| CanIf | bảng tĩnh, tìm tuyến tính; không có controller mode / PDU mode |
| Com | chỉ RX, signal byte-aligned big-endian, deadline monitoring bằng `Com_GetIPduAge` |
| StbM | 1 time base, nguồn NTP, đơn vị giây |
| EcuM | chỉ STARTUP + RUN, không sleep / shutdown |
| RTE | viết tay (không generator), gọi hàm trực tiếp |
| **project-specific** | `Gpt` (millis), `TimeSync` (AUTOSAR CanTSyn dùng SYNC/FUP, ở đây hỏi–đáp), `Cdd_DiagTester` (AUTOSAR Classic chỉ chuẩn hóa Dcm phía server; tester / flasher là CDD) |
| Ngoài AUTOSAR | Wi-Fi, HTTP, SPIFFS, Supabase, USB-Serial cho Qt (`lib/Infra`, transport của `Swc_IviGateway`) |

## 6. Kiểm chứng (cập nhật phase 9)

- `cosim_update`: 28 case × 3 ECU với bootloader thật (xem `STM32_OTA.md` §F). `test_update_logic` 26 case, thông báo 38 case.
- Co-sim app: sự kiện từ task khác → hàng đợi → danh sách thông báo (4 case). Check 46 file 0 lỗi 0 warning.
- Phân vùng flash: `partitions.csv` bỏ `app1` (ESP32 không tự OTA), SPIFFS 192 KB → **2.06 MB**; lần nạp đầu SPIFFS được format.

## 6a. Kiểm chứng (phase 8)

- Co-sim: thông báo DTC tự đọc sau khi frame status đổi (đúng giờ, đúng lốp), "Đã hết", số lần, xóa lỗi; DTC áp suất thấp → `lowDtc` + thông báo đúng lốp; pin yếu sau 5 s, hết khi sạc; MCU mất kết nối / kết nối lại.
- `test/host`: `test_notification_logic` 28 case (sắp xếp, đọc/chưa đọc, 10 cái, đầy, NVS). Cài 5 lỗi cố ý (sai lốp, không đọc DTC, sai bit, đảo ngưỡng, báo mất kết nối sớm) → đều bị bắt (đảo ngưỡng: sau khi thêm case 96.4 kPa).

## 6a. Kiểm chứng (phase 7)

- `STM32/Test_Host/cosim` thêm `Swc_VehicleData`: pin % (11.4 V → 40 %, 12.6 V → 100 %), phát hiện sạc (−200 mA ≥ 10 s), gán lốp, gương theo IR, lốp lỗi khi rút BMP280.
- `test/host`: `check.sh` (40 file, 0 lỗi 0 warning), `test_vehicle_logic` (19 case). Cài 4 lỗi cố ý (số cell, đảo lốp, sai ECU gương, đảo chiều dòng sạc) → đều bị bắt.

## 6b. Kiểm chứng (phase 6)

- `Auto_STM32/Test_Host/cosim`: build **code ESP32 thật** (CanIf, Com, TimeSync, Rte, Swc_DiagManager, toàn bộ CDD)
  ghép với **code STM32 thật** (bootloader + app) trên PC; chỉ thay TWAI/FreeRTOS/SPIFFS. 3 ECU × 43 case pass.
  Cài 7 lỗi cố ý vào code ESP32 (định tuyến CanIf, byte Com, endian TimeSync, NRC 78, STmin, CRC, timeout online) → bắt được cả 7.
- Toàn bộ file ESP32: kiểm tra cú pháp/kiểu với stub Arduino + ArduinoJson thật, 0 lỗi 0 warning.
- **Chưa** build bằng PlatformIO (không có SDK ESP32 ở môi trường Copilot), **chưa** chạy trên board.
