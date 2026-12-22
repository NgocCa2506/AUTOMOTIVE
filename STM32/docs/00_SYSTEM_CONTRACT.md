## 00 - System Contract

> Cập nhật: 2026-12-02 (v2). Các mục thay đổi so với v1 được đánh dấu **[v2]**.

### 1. Mục đích

Tài liệu này là nguồn thống nhất ở cấp hệ thống. Mọi thay đổi ở Bootloader, Application, DTC Storage, ESP32 hoặc IVI phải kiểm tra lại tài liệu này trước.

### 2. Phần cứng đã chốt **[v2]**
- 1 ESP32: CAN/UDS Tester, OTA Manager, Time Source, Power Manager/Gateway. CAN dùng TWAI nội.
- 3 STM32F103C8T6 (board Blue Pill, HSE 8 MHz), mỗi MCU có 1 LED.
- CAN transceiver: module SN65HVD230 (3.3 V) cho cả 4 node.
- MCU1: 2 x BMP280 (SPI) + 1 x LM393 IR (digital).
- MCU2: 1 x INA219 (I2C).
- MCU3: 2 x BMP280 (SPI) + 1 x LM393 IR (digital).
- IVI: app Qt trên **Ubuntu**, kết nối ESP32 qua **USB-Serial JSON** (CP2102, 115200) **[v3]**; ESP32 vẫn có HTTP cho web dashboard.
- Relay do ESP32 điều khiển, cấp/ngắt nguồn cho 3 STM32 + sensor.
- ESP32 và IVI phải có nguồn độc lập với nhánh nguồn do relay điều khiển.
- CAN bus: chỉ giữ điện trở 120 Ω ở 2 node ngoài cùng (CANH–CANL đo ≈ 60 Ω khi tắt nguồn).

### 2a. Pin map STM32 **[v2 - mới]**

| Chức năng | MCU1 | MCU2 | MCU3 |
|---|---|---|---|
| CAN RX / TX (remap) | PB8 / PB9 | PB8 / PB9 | PB8 / PB9 |
| SPI1 SCK / MISO(SDO) / MOSI(SDA) | PA5 / PA6 / PA7 | – | PA5 / PA6 / PA7 |
| BMP280 #1 CS | PA4 | – | PB1 |
| BMP280 #2 CS | PB0 | – | PA3 |
| LM393 IR DO | PB7 | – | PB7 |
| I2C1 SCL / SDA (INA219 @0x40) | – | PB6 / PB7 | – |
| LED (active low) | PC13 | PC13 | PC13 |
| Debug log USART1 TX 115200 | PA9 | PA9 | PA9 |
| SWD (ST-Link) | PA13 / PA14 | PA13 / PA14 | PA13 / PA14 |

Ghi chú:
- PB7 là IR ở MCU1/MCU3 và SDA ở MCU2 → tách bằng build variant, không xung đột.
- 2 BMP280 dùng chung SPI: lúc init phải kéo CS của **cả 2** xuống LOW 1 lần để cả 2 chip vào chế độ SPI trước khi giao tiếp.
- Log UART: **chưa làm** – firmware hiện không in log qua USART1 (debug bằng LED + UDS). PA9 để trống.

### 2b. Thay đổi v3 (phase 6–7) **[v3]**
- ESP32 viết theo AUTOSAR phân lớp (`ESP32/docs/ARCHITECTURE.md`), là UDS tester; bỏ giao thức OTA cũ 0x321/0x322 và dây NRST.
- Pin xe = **3S Li-ion** đo bằng INA219 (MCU2): % theo đường cong xả, < 20 % đỏ + "Pin yếu", > 90 % xanh, đang sạc xanh.
- 4 BMP280 = 4 lốp (MCU1 #1/#2 trước trái/phải, MCU3 #1/#2 sau trái/phải); 2 IR = 2 gương (MCU1 trái, MCU3 phải).
- Mọi setting của app Qt lưu trong **NVS của ESP32**, có hiệu lực ngay; không có ESP32 → app chạy mặc định + "Không kết nối với xe".
- Phase 8: thông báo (ESP32 giữ 10 cái trong NVS), DTC áp suất lốp thấp 0x914116 / 0x914216 (MCU1/3 6 DTC), giờ dự phòng từ PC chạy app Qt khi ESP32 không có NTP.
- **Phase 9**: OTA do người dùng quyết định (Chấp nhận / Từ chối), nạp khi tắt máy / khởi động lại từ menu ổ khóa;
  ESP32 giữ bản sao lưu firmware đang chạy (UDS 0x23) và **khôi phục bản cũ** khi cập nhật lỗi (thử lại 2 lần, chạy thử 10 s);
  bootloader có **boot window 100 ms** để cứu App treo. SPIFFS ESP32 192 KB → 2.06 MB.
- Tài liệu phase 9 (OTA chấp nhận/từ chối, menu ổ khóa, sao lưu + rollback): `ESP32/docs/STM32_OTA.md`, `APP_QT/docs/NOTIFICATIONS.md`.

### 3. Chức năng chính
- Sensor monitoring và truyền dữ liệu CAN.
- UDS diagnostics: đọc/xóa DTC, đọc DID/live data.
- OTA firmware STM32 qua UDS Bootloader.
- IVI giám sát/chẩn đoán/yêu cầu OTA.
- ESP32 cung cấp thời gian thực cho STM32 khi có lỗi và quản lý điều kiện nguồn OTA. **[v2]**

### 4. Nguyên tắc AUTOSAR Classic
- Application STM32 phải triển khai các module chuẩn theo AUTOSAR Classic SWS tương ứng, không chỉ mô phỏng tên/layer.
- Module giữ lại phải có responsibility, API/callback và configuration đúng vai trò AUTOSAR. Được phép đơn giản hóa phạm vi (ít channel, API đồng bộ…) nhưng phải ghi rõ phần đơn giản hóa.
- Thành phần ngoài chuẩn phải được ghi rõ Project-specific hoặc CDD.
- Không gọi I2C là AUTOSAR MCAL chuẩn. INA219 truy cập I2C HW từ CDD project-specific.
- **[v2]** Code viết thanh ghi trực tiếp, không dùng HAL/CMSIS. Register map tự viết (`Platform/`), đánh dấu project-specific.
- **[v2]** Build: Makefile + arm-none-eabi-gcc, `make ECU=1|2|3`.

### 5. Một codebase, ba build variant **[v2]**

Một codebase được build thành Bootloader + Application cho 3 ECU:
- MCU1 / Environment variant A (2 BMP280 + IR).
- MCU2 / Power variant (INA219).
- MCU3 / Environment variant B (2 BMP280 + IR, khác chân CS).

#if chỉ dùng để chọn compile-time configuration/component. Không rải #if MCU1/MCU2/MCU3 trong logic của module AUTOSAR dùng chung.

### 6. Memory map chuẩn

| Vùng | Start | Size | End exclusive |
|---|---|---|---|
| Bootloader | 0x08000000 | 16 KB | 0x08004000 |
| OTA Flag | 0x08004000 | 1 KB | 0x08004400 |
| App Header | 0x08004400 | 1 KB | 0x08004800 |
| Application | 0x08004800 | 44 KB / 45,056 B | 0x0800F800 |
| DTC Storage | 0x0800F800 | 2 KB | 0x08010000 |

Flash page = 1 KB. RAM = 20 KB.

### 7. UDS đã chốt **[v2]**

#### Diagnostic (Application)
- 0x14 ClearDiagnosticInformation
- 0x19 ReadDTCInformation
- 0x22 ReadDataByIdentifier

#### OTA / Programming
- 0x10 DiagnosticSessionControl
- 0x11 ECUReset
- 0x31 RoutineControl
- 0x34 RequestDownload
- 0x36 TransferData
- 0x37 RequestTransferExit

#### Dùng chung
- 0x3E TesterPresent

Không triển khai trong phạm vi demo: **0x27 SecurityAccess [v2 - bỏ]**, 0x28, 0x2E, 0x85.

Chi tiết byte-level: xem `80_CAN_UDS_CONTRACT.md`.

### 8. Quy tắc OTA bắt buộc **[v2]**
- OTA package = **1 file** `[App Header 1 KB][App Code]`, do tool Python (`ota_pack.py`) gộp sau khi build. Header và App Code vẫn là 2 phần logic riêng.
- Tool tính AppSize, AppCRC32, Version, ECU ID và tạo App Header trước khi đóng gói OTA. Không build lại App sau khi tính CRC.
- ESP32 kiểm tra ECU ID, Header, AppSize, file consistency và CRC trước khi yêu cầu OTA.
- Bootloader kiểm tra lại địa chỉ/kích thước trước khi erase.
- Ràng buộc tuyệt đối: APP_START + AppSize <= DTC_START và AppSize <= 45056.
- CRC: CRC-32 IEEE (= Python `zlib.crc32`), STM32 tính bằng software.
- Thứ tự nạp: erase App Header/App -> nhận package (Bootloader **giữ Header trong RAM**, ghi App Code vào Flash) -> CRC Flash -> nếu OK mới ghi App Header -> clear OTA Flag -> reset.
- CRC fail: không ghi App Header, không clear OTA Flag, không jump App.

### 9. Quy tắc boot

Reset -> Bootloader -> OTA Flag -> App Header -> App CRC -> Vector Table -> Jump App.

### 10. DTC persistent storage **[v2]**

Mỗi loại DTC có tối đa một record persistent (logic):
- DTC Code
- Status
- Occurrence Counter
- First timestamp + Last timestamp (Unix time từ ESP32)
- Freeze Frame (lần lỗi đầu tiên)

IVI tự ánh xạ DTC Code thành tên cảm biến, tên lỗi, mô tả và hướng dẫn hiển thị; STM32 không lưu chuỗi mô tả.

Lưu trữ kiểu Fee (append + 2 page luân phiên), chi tiết ở `50_DTC_STORAGE_2KB.md`. Danh sách DTC cố định theo ECU (≤ 4 DTC/ECU) nên storage không thể đầy trong phạm vi demo; quy tắc "không ghi đè Active DTC" vẫn giữ.

### 11. OTA power condition
- RUNNING: không cho OTA.
- STOPPED: có thể cho OTA nếu nguồn phù hợp.
- Vehicle state trong demo được IVI gửi cho ESP32 ở runtime.
- #if chỉ được dùng để chọn nguồn Vehicle State (IVI/FIXED/future CAN signal), không dùng để đổi trạng thái runtime.
- Khi IVI yêu cầu Power OFF trong OTA, ESP32 giữ relay ON cho đến khi OTA kết thúc/an toàn rồi mới ngắt nguồn STM32.
- Relay ON -> ESP32 chờ ≥ 500 ms (ECU boot xong) rồi mới gửi UDS.

### 12. Phân chia công việc **[v2 - mới]**
- STM32 (Bootloader + Application): Copilot phát triển, chia 5 phiên (xem `PROGRESS.md`).
- ESP32, Web, Qt IVI: Ca phát triển. Sau khi xong, Ca gửi source ESP32 để Copilot chỉnh cho khớp `80_CAN_UDS_CONTRACT.md` (phiên 6).

### 13. Change-control rule

Nếu thay đổi một trong các mục sau phải xem lại tất cả tài liệu liên quan: memory map, pin map, UDS SID, CAN ID, OTA package format, ECU ID, App limit, DTC record format, DTC list, power/vehicle-state contract hoặc CAN routing.
