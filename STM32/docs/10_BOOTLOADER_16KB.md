## 10 - Bootloader Partition (16 KB)

> Cập nhật: 2026-12-02 (v3, phase 3 code). Thay đổi so với v2: quy tắc clear OTA Flag (b), S3/10 01 trong Bootloader, Boot Info, FF01 trả 0x78.

### Phạm vi
- Flash: 0x08000000 - 0x08003FFF.
- Kích thước tối đa: 16 KB. Mục tiêu build: < 14 KB; 14-16 KB cảnh báo; > 16 KB fail (linker báo lỗi).
- **[v3]** 16 byte cuối (0x08003FF0) = Boot Info: magic "BOOT", version Bootloader, ECU ID. App đọc để trả DID 0xF180.

### Trách nhiệm
- Chạy đầu tiên sau reset.
- Đọc/validate OTA Flag.
- Nếu không OTA, validate App Header, App CRC và vector table rồi jump App.
- Nếu OTA/app invalid, ở lại Bootloader và phục vụ UDS programming trên CAN.
- Xử lý UDS: 0x10, 0x11, 0x22, 0x31, 0x34, 0x36, 0x37, 0x3E (không có 0x27).
- Erase/write Application bằng Fls (viết thanh ghi FPEC).
- CRC32 vùng App đã ghi.
- Ghi App Header chỉ khi toàn bộ App hợp lệ.
- Clear OTA Flag chỉ sau khi App Header ghi thành công (ngoại lệ (b) bên dưới).
- Reset và jump App.
- LED đảo mỗi 500 ms khi đang ở Bootloader/OTA.

### Không thuộc Bootloader
- Không đọc BMP280/INA219/LM393.
- Không chạy Sensor SWC/RTE Application đầy đủ.
- Không tạo/quản lý DTC.
- Không xóa DTC Storage trong OTA bình thường.
- Không gửi sensor data định kỳ.

### Module
Mcu, Port, Dio, Gpt (SysTick, project-specific), Wdg, Can, Fls, CanIf, CanTp, PduR, Dcm (subset), Crc, BootIf (project-specific).

### Boot flow
RESET
  -> Mcu (72 MHz), IWDG, Port, Fls
  -> OTA Flag hợp lệ (magic, request, ECU ID, CRC) = OTA_REQUEST -> Programming session
  -> App Header (magic, version, header CRC, ECU ID, layout) + App CRC + MSP/Reset_Handler OK
       -> **[phase 9] boot window 100 ms**: CAN + Dcm chạy, Default session; nhận "10 02" -> ở lại bootloader
          (Programming session), không nhận -> Jump App
  -> nếu không: Default session, chờ tester

Jump App: tắt CAN IRQ + SysTick, clear NVIC, VTOR = 0x08004800, set MSP, nhảy Reset_Handler của App.

### Boot window **[phase 9]**
- `BOOT_WINDOW_MS = 100` (`Bootloader/Boot_Ctrl.h`), quyết định bằng `Boot_WindowHold()`.
- Lý do: App mới có CRC đúng nhưng **treo / không trả lời UDS** thì App không thể tự vào bootloader. ESP32 ngắt relay
  ~300 ms, bật lại rồi gửi `10 02` mỗi ~15 ms trong 1.5 s -> bắt được ECU trong cửa sổ -> nạp lại bản dự phòng.
- Không có OTA Flag nào được ghi trong cửa sổ: mất điện lúc đó thì lần sau vẫn nhảy App như bình thường.
- Đổi lại: ECU khởi động chậm hơn 100 ms (frame CAN đầu tiên của App ~100 ms sau khi cấp nguồn).
- Kiểm chứng: `Test_Host/cosim/cosim_update.cpp` mô phỏng đúng cửa sổ này với bootloader thật.

### Programming flow
(App) 10 03 -> 10 02 -> ghi OTA Flag -> 50 02 -> reset
(Boot) Programming session
 -> 31 01 FF00: 7F 31 78, erase App Header page rồi Application (bỏ qua page đã trắng) -> 71 01 FF00 00
 -> 34 00 44 0x08004400 (1024 + AppSize): kiểm tra địa chỉ, 1024 < size <= 1024 + 45056, đã erase
 -> 36 x N (max 256 B/block, BSC 01..FF->00, block lặp lại được chấp nhận không ghi lại)
      1024 byte đầu (Header page) giữ trong RAM; phần còn lại ghi vào 0x08004800...
 -> 37 (đủ size)
 -> 31 01 FF01: 7F 31 78, rồi
      Header RAM hợp lệ + ECU ID + AppSize == size - 1024 + CRC App trên Flash + vector
      -> OK: ghi App Header -> đọc lại kiểm tra -> clear OTA Flag -> status 00
      -> Fail: không ghi Header, giữ OTA Flag -> status 01
 -> 11 01 -> reset -> jump App mới

### Rời Programming **[v3]**
| Sự kiện | App hợp lệ | App hỏng |
|---|---|---|
| 10 01 | 50 01 -> clear OTA Flag -> reset -> App | 50 01, ở lại Bootloader (Default), giữ Flag |
| S3 timeout 5 s | clear OTA Flag -> reset -> App | ở lại Bootloader (Default), giữ Flag, chờ 10 02 |

Trường hợp "App hợp lệ + OTA Flag" xảy ra khi tester gửi 10 02 rồi biến mất trước khi erase → App không bị kẹt trong Bootloader.

### Timing
- S3 = 5 s, P2 = 50 ms, P2* = 5000 ms, NRC 0x78 gửi lại mỗi 2 s.
- Erase 1 page ≈ 20–40 ms (CPU stall): mỗi chu kỳ Dcm (1 ms) erase 1 page.

### Safety invariants
- Không erase trước khi kiểm tra kích thước/địa chỉ.
- Fls của Bootloader chỉ cho ghi: OTA Flag, App Header, Application. Không bao giờ ghi vùng Bootloader/Boot Info hoặc DTC Storage.
- Mỗi half-word ghi xong đều đọc lại so sánh.
- Không write App Header trước khi CRC App OK.
- Không clear OTA Flag trước khi App Header hợp lệ (trừ khi App cũ vẫn hợp lệ, xem bảng trên).
- Không jump App nếu Header/CRC/vector invalid.
- Mất nguồn/mất CAN giữa OTA: không có Header -> không jump; Flag còn -> vào lại Programming chờ retry.
