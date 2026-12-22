## 80 - CAN / UDS Contract (STM32 <-> ESP32)

> v4 (2026-12-03, phase 5 code). File byte-level duy nhất mà STM32 và ESP32 cùng bám theo.
> CAN ID chưa được Ca xác nhận là không trùng code ESP32 – đổi ở `Config/CanIf_Cfg.h` nếu cần.

### 1. Bus
- Classic CAN 2.0A, 11-bit ID, 500 kbit/s, DLC 8. ISO-TP padding 0xAA. Số đa byte: big-endian.

### 2. CAN ID

| ID | Hướng | Nội dung |
|---|---|---|
| 0x7E0 / 0x7E1 / 0x7E2 | ESP32 → MCU1/2/3 | UDS physical request |
| 0x7E8 / 0x7E9 / 0x7EA | MCU1/2/3 → ESP32 | UDS response |
| 0x7DF | ESP32 → all | UDS functional (chỉ Single Frame) |
| 0x110, 0x111, 0x11F | MCU1 → | BMP280 #1, #2, Status (100 ms) |
| 0x120, 0x12F | MCU2 → | INA219, Status (100 ms) |
| 0x130, 0x131, 0x13F | MCU3 → | BMP280 #1, #2, Status (100 ms) |
| 0x6F1 / 0x6F2 / 0x6F3 | MCU1/2/3 → ESP32 | Xin giờ (khi có DTC mới) |
| 0x6F0 | ESP32 → all | Trả giờ |

Bootloader không gửi frame chu kỳ → mất 0x1nF > 500 ms = ECU offline / đang ở Bootloader.

### 3. Frame chu kỳ (100 ms)

BMP280 (0x1n0 / 0x1n1): [0–1] nhiệt s16 0.01 °C · [2–5] áp suất u32 Pa · [6] valid · [7] alive
INA219 (0x120): [0–1] mV u16 · [2–3] mA s16 · [4–5] mW u16 · [6] valid · [7] alive
Status (0x1nF): [0] IR (1/0/FF) · [1] số DTC confirmed · [2] 1 = có DTC đang lỗi · [3–5] App version · [6] bitmap lỗi: bit0/1 sensor #1(INA)/#2 không hợp lệ, **bit2/3 DTC áp suất thấp #1/#2 (phase 8)** · [7] alive

### 4. Time sync (đã implement)
- ECU → 0x6F0+n: `01 00 00 00 00 00 00 00`, chỉ gửi khi có DTC mới lỗi.
- ESP32 → 0x6F0: `[unix u32 BE][synced: 1 = đã NTP, 0 = chưa][00 00 00]`, trả trong < 100 ms.
- Quá 100 ms / synced = 0 → ECU lưu FFFFFFFF.

### 5. ISO-TP
- FC do ECU gửi: CTS, BS 0, STmin 1 ms. ECU nhận tối đa 264 B. N_Bs / N_Cr 1000 ms.

### 6. UDS timing
- P2 50 ms, P2* 5000 ms (`00 32 01 F4`). 7F xx 78 → chờ tiếp ≤ 5 s. S3 5 s → gửi `3E 80` mỗi 2 s.

### 7. Trình tự OTA

| # | Request | Response OK |
|---|---|---|
| 1 | 10 03 | 50 03 00 32 01 F4 |
| 2 | 10 02 | 50 02 … (App ghi OTA Flag, reset; chờ ≥ 500 ms) |
| 3 | 22 F1 A0 | 62 F1 A0 0n 01 (Bootloader) |
| 4 | 31 01 FF 00 | 71 01 FF 00 00 (nhiều 7F 31 78) |
| 5 | 34 00 44 08 00 44 00 + size(4) | 74 20 01 02 (size = file OTA = 1024 + AppSize) |
| 6 | 36 BSC data(≤256) | 76 BSC (BSC 01..FF→00; lặp block → 76, không ghi lại) |
| 7 | 37 | 77 |
| 8 | 31 01 FF 01 | 71 01 FF 01 00 (01 = fail) |
| 9 | 11 01 | 51 01 |
| 10 | 22 F1 89 | 62 F1 89 MM mm pp |

ECU đã ở Bootloader: 10 02 rồi từ bước 4. OTA không đụng vùng DTC.

**[phase 9]** ECU không trả lời bước 1 (App treo): ESP32 ngắt relay ~300 ms, bật lại, gửi `10 02` mỗi ~15 ms trong 1.5 s
→ bootloader nhận trong **boot window 100 ms** → 50 02 → tiếp từ bước 4 (`10_BOOTLOADER_16KB.md`).
Chính sách thử lại / chạy thử 10 s / khôi phục bản cũ: `ESP32/docs/STM32_OTA.md`.

### 8. Diagnostic (App)

| Request | Response |
|---|---|
| 22 DID… | DID: F180, F186, F189, F1A0, 0101, 0102, 0103 (MCU1/3), 0201 (MCU2) |
| 19 01 mask | 59 01 7F 01 count(2) |
| 19 02 mask | 59 02 7F {DTC(3) status}* |
| 19 04 DTC(3) 01 | 59 04 DTC status 01 01 01 00 FF(12) |
| 19 06 DTC(3) FF | 59 06 DTC status 01 occ 10 first(4) 11 last(4) |
| 14 FF FF FF | (7F 14 78) 54 |
| **23 24** addr(4) len(2) | **63** data(len) – **phase 9**, chỉ Extended session, chỉ vùng `0x08004400..0x0800F7FF` (App Header + App), 1..256 B; ngoài vùng → 7F 23 31, Default → 7F 23 7F, ALFID khác → 7F 23 13. Dùng để ESP32 **sao lưu firmware đang chạy** (vùng này = đúng 1 file OTA). Thực tế cần SecurityAccess 0x27 – dự án bỏ 0x27 (đơn giản hóa). |

Danh sách DTC, freeze frame: `50_DTC_STORAGE_2KB.md`. IVI map DTC → mô tả.

### 9. Session / service matrix

| SID | App Default | App Extended | Boot Default | Boot Programming |
|---|---|---|---|---|
| 10, 11, 22, 3E | ✓ | ✓ | ✓ | ✓ |
| 14, 19 | ✓ | ✓ | – | – |
| 23 (phase 9) | – | ✓ | – | – |
| 31, 34, 36, 37 | – | – | – | ✓ |
