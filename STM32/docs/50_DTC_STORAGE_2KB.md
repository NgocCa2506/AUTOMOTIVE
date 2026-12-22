## 50 - DTC Storage Partition (2 KB)

> v3 (2026-12-03, phase 5 code). Thay đổi so với v2: record 24 B dữ liệu/NvM block (DTC code lấy từ cấu hình), lấy giờ trong Dem_MainFunction.

### Phạm vi
- Flash 0x0800F800 - 0x0800FFFF (2 page × 1 KB). Bootloader và OTA không ghi được (Fls window). `make flash` không xóa vùng này.

### Chuỗi module
Swc_Sensor → RTE → **Dem** (debounce, status) → **NvM** (1 block / event) → **MemIf** → **Fee** → **Fls**.

### Dữ liệu mỗi DTC (Dem_EventRecordType, 24 B = 1 NvM block)

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | UDS status byte |
| 1 | 1 | Occurrence (bão hòa 255) |
| 2 | 1 | Freeze frame valid |
| 3 | 1 | Reserved |
| 4 | 4 | First timestamp (Unix, LE, FFFFFFFF = unknown) |
| 8 | 4 | Last timestamp |
| 12 | 12 | Freeze frame (lần lỗi đầu tiên) |

DTC code không lưu trong flash: NvM block id = chỉ số event → `Config/Dem_Cfg.c`.

### Fee
- Page: header 16 B (seq, ~seq, reserved, magic **ghi cuối**) + 31 record × 32 B.
- Record 32 B: blockNumber(2) ~blockNumber(2) data(24) CRC32(4).
- Ghi = nối thêm; đọc = record hợp lệ mới nhất của block.
- Page đầy → xóa page kia, chép bản mới nhất của **mọi** block, ghi header (seq+1) → đổi page.
- Khởi động: page có magic hợp lệ và seq lớn nhất là active; không có → format.
- Mất điện: record dở bị CRC loại; swap dở chưa có magic → page cũ vẫn dùng.

### Quy tắc Dem
- Debounce: 3 × PREFAILED → FAILED, 3 × PREPASSED → PASSED (SWC báo mỗi 100 ms → 300 ms).
- PASSED → FAILED: TF, TFTOC, PDTC, CDTC, TFSLC = 1; TNCSLC, TNCTOC = 0; occurrence +1; freeze frame nếu chưa có.
- Đang FAILED: không tính thêm.
- FAILED → PASSED: TF = 0 (chỉ RAM; CDTC giữ).
- Khởi động: đọc NvM, TF/TFTOC = 0, TNCTOC = 1.
- 0x14 FFFFFF: format Fee, mọi event về mặc định (TNCSLC|TNCTOC).

### Timestamp
1. Event lỗi → Dem gửi `0x6F0+n [01]` (Com, event-triggered).
2. ESP32 trả `0x6F0 [unix BE 4 B][synced]`.
3. Dem_MainFunction (10 ms) ghi flash **1 lần** cho mọi event đang chờ: có giờ hợp lệ → dùng; quá 100 ms hoặc synced = 0 → FFFFFFFF.
4. Lần lỗi đầu tiên (occurrence = 1): first = last = ts; sau đó chỉ cập nhật last.

### Danh sách DTC

| DTC | Hiển thị | ECU | FAILED | PASSED |
|---|---|---|---|---|
| 0x911013 | B1110-13 | MCU1/3 | BMP280 #1 không trả lời / sai chip ID | đọc OK |
| 0x912013 | B1120-13 | MCU1/3 | BMP280 #2 | đọc OK |
| 0x913098 | B1130-98 | MCU1/3 | max nhiệt 2 sensor > 40.00 °C | < 38.00 °C |
| 0x921013 | B1210-13 | MCU2 | INA219 không trả lời / mất calibration | đọc OK |
| 0x922019 | B1220-19 | MCU2 | \|dòng\| > 500 mA | < 450 mA |
| 0x923016 | B1230-16 | MCU2 | bus < **9.6 V** (3S, 3.2 V/cell) **[phase 7]** | > **9.9 V** |
| 0x914116 | B1141-16 | MCU1/3 | BMP280 #1 < 95.0 kPa **[phase 8]** | > 97.0 kPa |
| 0x914216 | B1142-16 | MCU1/3 | BMP280 #2 < 95.0 kPa **[phase 8]** | > 97.0 kPa |
| 0xC07388 | U0073-88 | all | CAN bus-off | hết bus-off |

LM393 IR: không sinh DTC.

### Freeze frame (12 B, big-endian)
- MCU1/3: T#1 s16 0.01 °C, P#1 u32 Pa, T#2 s16, P#2 u32.
- MCU2: bus mV u16, dòng mA s16, công suất mW u16, uptime s u32, FF FF.

### UDS
- 19 01 mask → 59 01 7F 01 count(2)
- 19 02 mask → 59 02 7F {DTC(3) status}*
- 19 04 DTC 01|FF → 59 04 DTC status [01 01 01 00 FF(12)]
- 19 06 DTC 01|10|11|FF → 59 06 DTC status [01 occ][10 first(4)][11 last(4)]
- 14 FF FF FF → (7F 14 78) 54. Nhóm khác → NRC 31.
- Chỉ trong App (Default/Extended). Bootloader → NRC 11.


### Phase 7 / 8 (đã chốt)
- **[phase 7, đã làm]** Pin là **3S Li-ion** (9.0–12.6 V): ngưỡng thấp áp đổi 3.0 V → **9.6 V**, hết lỗi > 9.9 V (`Config/Ecu_Cfg.h`). Quá dòng 500 mA giữ nguyên (xem lại khi test board).
- **[phase 8, đã làm]** DTC **áp suất lốp thấp** cho mỗi BMP280: `0x914116` (B1141-16, #1), `0x914216` (B1142-16, #2), FAILED < 95 kPa, PASSED > 97 kPa (cố định lúc build). MCU1/MCU3 tăng 4 → **6 DTC** (`NVM_NUM_BLOCKS` 6, Fee vẫn đủ 31 record/page). Status frame byte 6 thêm bit2/bit3 = lốp #1/#2 đang có DTC áp suất thấp → ESP32/Qt nháy bánh.
  Event id 4/5 (sau bus-off) để DTC cũ giữ nguyên NvM block; MCU2 vẫn 4 event. Chỉ báo khi có giá trị hợp lệ
  (rút cảm biến: giữ trạng thái cũ, DTC cảm biến 911013/912013 báo riêng). Ngưỡng `APP_LOWPRESS_SET_PA` / `_CLR_PA` trong `Config/Ecu_Cfg.h`.
- Gán lốp (ESP32 `Gw_Cfg.h`): MCU1 #1 = trước trái, MCU1 #2 = trước phải, MCU3 #1 = sau trái, MCU3 #2 = sau phải.
