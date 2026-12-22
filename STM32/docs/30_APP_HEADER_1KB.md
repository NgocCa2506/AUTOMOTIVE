## 30 - App Header Partition (1 KB)

> Cập nhật: 2026-12-02 (v2). Thêm layout byte-level, package 1 file, cách Bootloader ghi Header.

### Phạm vi
- Flash: 0x08004400 - 0x080047FF.
- 1 KB là một page riêng; header thực tế dùng 32 byte, phần còn lại 0xFF.

### Vai trò

App Header là metadata và valid marker của Application. Bootloader chỉ coi App là ứng viên hợp lệ khi Header hợp lệ.

### Layout (32 byte, little-endian) **[v2]**

| Offset | Size | Field | Ghi chú |
|---|---|---|---|
| 0x00 | 4 | Magic | 0x48505041 ("APPH") |
| 0x04 | 2 | Header version | 0x0001 |
| 0x06 | 1 | ECU ID | 1..3 |
| 0x07 | 1 | Reserved | 0xFF |
| 0x08 | 4 | SW Version | 0x00MMmmpp (major, minor, patch) |
| 0x0C | 4 | App start | 0x08004800 |
| 0x10 | 4 | AppSize | byte, 8..45056 |
| 0x14 | 4 | AppCRC32 | CRC-32 IEEE (= zlib.crc32) của App Code |
| 0x18 | 4 | Build time | Unix time lúc đóng gói |
| 0x1C | 4 | Header CRC32 | CRC-32 của byte 0x00..0x1B |

### Cách tạo **[v2]**

App Code và App Header là hai phần logic riêng, được tool gộp thành **1 file OTA**.

Build Application -> app_mcuX.bin
`ota_pack.py pack`
 -> tính AppSize
 -> tính AppCRC32
 -> lấy Version (tham số VERSION của Makefile)
 -> lấy ECU ID theo build variant
 -> kiểm tra vector table của app.bin trỏ đúng 0x08004800
 -> tạo Header 1 KB (pad 0xFF)
 -> xuất ota_mcuX_vA.B.C.bin = [Header 1 KB][app.bin]

Không build lại Application sau khi tính CRC.

`ota_pack.py factory`: gộp boot.bin + file OTA thành 1 image nạp bằng ST-Link lần đầu (OTA Flag page để 0xFF).
`ota_pack.py info`: kiểm tra 1 file OTA.

### Khi OTA
- ESP32 đọc App Header từ file OTA để pre-check.
- ESP32 gửi nguyên file (Header + App) bằng 0x34/0x36 về địa chỉ 0x08004400.
- Bootloader giữ 1 KB Header trong RAM, chưa ghi Header partition.
- Bootloader ghi App Code trước.
- Bootloader tính CRC trên Flash và so với AppCRC32.
- Chỉ khi CRC OK mới ghi Header vào partition này.

### Validate trước jump

Bootloader kiểm tra tối thiểu:
- Magic + Header version.
- Header CRC đúng.
- ECU ID đúng ECU hiện tại.
- 0 < AppSize <= 45056.
- APP_START == 0x08004800 và APP_START + AppSize <= 0x0800F800.
- App CRC đúng.
- Vector table hợp lệ: MSP trong RAM, Reset_Handler có bit Thumb và nằm trong App.

### DID liên quan
- 0xF189: SW Version (3 byte) đọc từ Header, 0xFFFFFF nếu Header invalid.
