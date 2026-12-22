## 20 - OTA Flag Partition (1 KB)

> Cập nhật: 2026-12-02 (v3, phase 3 code).

### Phạm vi
- Flash: 0x08004000 - 0x080043FF.
- Một page Flash riêng để erase/write độc lập.

### Mục đích

Lưu trạng thái persistent để Bootloader biết reset hiện tại có phải đi vào OTA/Programming hay không.

### Layout (16 byte đầu page, little-endian)

| Offset | Size | Field | Giá trị |
|---|---|---|---|
| 0x00 | 4 | Magic | 0x4741464F ("OFAG") |
| 0x04 | 4 | Request | 0x50524F47 = OTA_REQUEST |
| 0x08 | 1 | ECU ID | 1..3 |
| 0x09 | 3 | Reserved | 0xFF |
| 0x0C | 4 | CRC32 | CRC-32 (zlib) của 12 byte đầu |

- Page trắng (0xFF) = NORMAL.
- Magic/CRC/ECU ID sai = invalid -> coi như NORMAL; Bootloader vẫn kiểm tra App đầy đủ trước khi jump.

### Writer / Reader
- Application: ghi OTA_REQUEST khi nhận 10 02 (chỉ từ Extended session), đọc lại kiểm tra, trả 50 02 rồi reset. Ghi lỗi -> NRC 0x22.
- Bootloader: reader; clear (erase page) khi:
  - (a) FF01 OK và App Header đã ghi + đọc lại hợp lệ, hoặc
  - (b) **[v3]** tester rời Programming (10 01 / S3) trong khi App vẫn hợp lệ.

### Quy tắc an toàn
- Flag lỗi CRC = invalid; không dùng giá trị hỏng để jump thiếu kiểm tra App.
- Mất nguồn giữa OTA: Flag vẫn OTA_REQUEST, App đã bị erase -> Bootloader không jump.
- OTA failure (FF01 status 01): giữ OTA_REQUEST để retry.
- App hỏng + S3 timeout: Bootloader ở lại Default session, giữ Flag, không reset vòng lặp.
