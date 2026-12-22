# STM32 – Firmware 3 ECU của dự án Auto (Bootloader + Application AUTOSAR)

Code viết thanh ghi, không HAL. Build bằng Makefile + arm-none-eabi-gcc. Một codebase, 3 biến thể `ECU=1|2|3`.
Tài liệu hệ thống (contract chung với ESP32 / Qt): **`docs/README_SYSTEM_DOCS.md`** (00–80). Tiến độ: `../PROGRESS.md`.

> Phase 9: UDS **0x23** (đọc firmware để ESP32 sao lưu, `Services/Dcm_Mem.c`) và **boot window 100 ms** trong bootloader (cứu App treo khi cập nhật) – `docs/10_BOOTLOADER_16KB.md`, `docs/80_CAN_UDS_CONTRACT.md`.
> Phase 8: thêm DTC áp suất lốp thấp 0x914116 / 0x914216 (< 95 kPa, hết > 97 kPa) – MCU1/3 có 6 DTC; `Test_Host/check_target.sh` kiểm cú pháp 342 lần biên dịch (3 ECU × boot/app/self-test/tester).
> Phase 7: ngưỡng thấp áp INA219 đổi 3.0 V → **9.6 V** (pin 3S Li-ion), test cập nhật theo; co-sim ESP32 kiểm thêm pin %, lốp, gương.

## 1. Cài công cụ trên Windows (1 lần)

| Công cụ                         | Ghi chú                                                                             |
| --------------------------------- | ------------------------------------------------------------------------------------ |
| Arm GNU Toolchain (arm-none-eabi) | Tick "Add path to environment variable"                                              |
| xPack Windows Build Tools         | `make` + `busybox` (`mkdir -p`, `rm -rf`). Thêm thư mục `bin` vào PATH |
| Python 3                          | Tick "Add python.exe to PATH" (dùng cho `Tools/ota_pack.py`)                      |
| STM32CubeProgrammer               | Thêm `...\STM32CubeProgrammer\bin` vào PATH (`STM32_Programmer_CLI`)           |

Mở **cmd mới**: `arm-none-eabi-gcc --version`, `make --version`, `python --version`, `STM32_Programmer_CLI --version`.

## 2. Cấu trúc

| Thư mục                      | Nội dung                                                                                                              | Loại                                               |
| ------------------------------ | ---------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------- |
| `Common/ Platform/ Startup/` | Kiểu AUTOSAR, register map tự viết, vector table                                                                    | project-specific (Platform, Startup)                |
| `MCAL/`                      | Mcu, Port, Dio, Gpt, Wdg, Can, Fls, Spi                                                                                | AUTOSAR MCAL (đơn giản hóa)                     |
| `ECUAL/`                     | CanIf, IoHwAb, Cdd_Bmp280, Cdd_Ina219 (+ I2C HW access)                                                                | CanIf/IoHwAb AUTOSAR; Cdd_* project-specific        |
| `Services/`                  | CanTp, PduR, Dcm, **Dcm_Dtc**, Com, **Dem, NvM, MemIf, Fee**, Crc, BootIf                                  | AUTOSAR (đơn giản hóa); BootIf project-specific |
| `App/`                       | Rte, Swc_Sensor, App_Dcm, App_Main                                                                                     | SWC + RTE tĩnh                                     |
| `Bootloader/`                | Boot_Main, Boot_Ctrl, Boot_Dcm, Boot_Info                                                                              |                                                     |
| `Config/`                    | Ecu (ngưỡng DTC), Dio, Port, CanIf, Fls, Dcm, Com, **Dem, NvM**                                                | cấu hình compile-time                             |
| `Linker/`                    | boot.ld (16 KB), app.ld (44 KB @0x08004800), standalone.ld                                                             |                                                     |
| `Tools/`                     | ota_pack.py, bin2c.py                                                                                                  |                                                     |
| `Test_Target/`               | Tester tích hợp (self-test, OTA tester, **time server**) – chỉ khi test                                      | test only                                           |
| `Test_Host/`                 | Test trên PC (Copilot chạy trước khi giao); `Test_Host/cosim` = code ESP32 (`../ESP32`) chạy ghép code STM32 | test only                                           |

## 3. Build

| Lệnh                                       | Kết quả                                                                      |
| ------------------------------------------- | ------------------------------------------------------------------------------ |
| `make ECU=1`                              | Boot + App có self-test → `build/ecu1/app_self_v1.0.0/factory_mcu1.bin`    |
| `make ECU=1 flash`                        | Build + nạp bằng ST-Link                                                     |
| `make ECU=1 TESTER=0 VERSION=1.0.0 flash` | **Bản thật** (không tester)                                           |
| `make all-ecus VERSION=1.0.1`             | 3 file OTA thật: `build/ecuN/app_0_v1.0.1/ota_mcuN_v1.0.1.bin` → Web/ESP32 |
| `make ECU=1 flash-boot`                   | Chỉ Bootloader (LED đảo 500 ms mãi)                                        |
| `make ECU=2 TARGET=1 flash-tester`        | Board 2 thành OTA tester cho ECU1                                             |
| `make erase-dtc`                          | Xóa riêng vùng DTC (2 KB)                                                   |

`flash` **không xóa DTC** (factory image dừng trước 0x0800F800). `flash-boot` / `flash-tester` xóa toàn chip.

## 4. Test – 1 board, cắm sensor thật, không cần dây CAN

```
make ECU=1 flash        (MCU1: 2 BMP280 + IR)
make ECU=2 flash        (MCU2: INA219)
make ECU=3 flash        (MCU3: 2 BMP280 + IR)
```

Thời gianLED PC13Đang làm0–2 s4 HzUDS bước 1–15 (CAN loopback)2–7 s**500 ms**Ở Bootloader (test App → Boot → App)7–10 s4 HzSensor (19–22), DTC (23–32): xóa, tạo lỗi giả, đọc lại, **reset**, đọc lại sau reset, xóasau đó**1 Hz**✅ PASS N nháy + nghỉ 2 s❌ bước N fail

Board tự reset **2 lần** trong lúc test (bước 15 và bước "11 01") – bình thường.

| Bước fail | MCU1 / MCU3                    | MCU2                        |
| ----------- | ------------------------------ | --------------------------- |
| 1–18       | diag / Bootloader              | diag / Bootloader           |
| 19, 20      | BMP280 #1 / #2 (dây, CS, VCC) | 19: INA219 · 20: frame CAN |
| 21, 22      | IR / frame CAN                 | –                          |
| 23–32      | DTC (mục 5)                   | 21–30: DTC                 |

Phase 5 dùng DTC **CAN bus-off (0xC07388)** làm lỗi giả, nên dù sensor thật đang có lỗi (vd INA219 đo 0 V → DTC thấp áp) thì bước DTC vẫn pass. ESP32 được giả lập bằng time server trong tester (trả giờ 0x66000000).

## 5. Phase 5 làm gì (chi tiết: `docs/50_DTC_STORAGE_2KB.md`)

- **Dem**: debounce 3 × 100 ms, status byte UDS, 1 record/DTC: status, số lần xảy ra, timestamp lần đầu + lần cuối, freeze frame lần đầu.
- **Lỗi mới** → gửi `0x6F0+n [01]` xin giờ ESP32 → chờ tối đa 100 ms → **ghi flash 1 lần**. Không trả lời / chưa sync NTP → timestamp `FFFFFFFF`.
- **NvM → MemIf → Fee → Fls**: Fee 2 page × 31 record, ghi nối, CRC từng record, swap khi đầy. Mất điện lúc ghi/swap không mất DTC.
- **UDS**: `19 01/02/04/06`, `14 FFFFFF`.
- **LED** (bản thật): tắt bình thường, sáng liên tục khi CAN lỗi, **nháy 2 s khi có DTC đang lỗi**. Frame 0x1nF byte 1/2 = số DTC confirmed / có DTC active.

Ngưỡng (đổi ở `Config/Ecu_Cfg.h`): áp suất lốp < 95 kPa (về > 97, phase 8), quá nhiệt > 40 °C (về < 38), quá dòng |I| > 500 mA (về < 450), thấp áp < **9.6 V** (về > 9.9 V, pin 3S – phase 7; tắt bằng `APP_UNDERVOLT_ENABLE 0`). IR không sinh DTC.

⚠️ MCU2: nếu chân VIN+/VIN− của INA219 chưa nối tải thì bus = 0 V → DTC thấp áp bật, LED nháy 2 s. Đúng logic; tắt `APP_UNDERVOLT_ENABLE` nếu không muốn.

## 6. Test OTA thật qua CAN (2 board)

A: `make ECU=1 TESTER=0 flash` · B: `make ECU=2 TARGET=1 flash-tester` · nối CAN (120 Ω 2 đầu) · reset B → B 1 Hz = A đã lên v1.0.1. OTA **không đụng vùng DTC**.

## 7. Test trên PC (tham khảo)

`make test` (cần gcc trên PC), co-sim: `make -C Test_Host/cosim`. Toàn bộ dự án: `../run_all_tests.sh`. Copilot đã chạy, pass hết:

- Sensor 27/18/27 case, DTC (Dem/NvM/Fee/UDS) 43 case/ECU, App self-test 11/10/11 kịch bản, Bootloader 39 case/ECU.
- Mất điện ở **mọi điểm** trong lúc Fee swap → không mất DTC, số lần không lùi.
- Cài 8 lỗi cố ý (Fee swap, thứ tự magic, Dem ghi trước khi có giờ, ghi đè first ts, không reset TF, 14 không xóa flash, đảo first/last, dòng âm) → bắt được cả 8.
- Phase 9: DTC test 54 case/ECU (+0x23); co-sim update 28 case × 3 ECU (bootloader thật + boot window).
- Phase 8: sensor MCU1/3 37 case (DTC áp suất thấp, vùng trễ 95–97 kPa); co-sim app 38/36/38.
- Phase 7: sensor MCU2 19 case (thêm vùng trễ 9.6–9.9 V); co-sim 3 ECU: boot 24 + app 27/25/27 (pin %, sạc, lốp, gương).
