## 40 - AUTOSAR Application Partition (44 KB)

> v3 (2026-12-03, phase 4 code).

### Phạm vi
- Flash 0x08004800 - 0x0800F7FF, tối đa 45,056 B. Vector table tại 0x08004800 (App set lại VTOR).

### Scheduler (EcuM/Os thay thế, project-specific)
- 1 ms: Can, CanTp.
- 10 ms: Dcm, IoHwAb (IR debounce), Com TX, Wdg.
- 100 ms: Sensor SWC qua RTE.

### Module

| Layer | Module | Loại |
|---|---|---|
| SWC | Swc_Sensor (Environment MCU1/3, Power MCU2) | AUTOSAR SWC, chỉ gọi Rte_* |
| RTE | Rte.c (tĩnh, viết tay) | AUTOSAR (đơn giản hóa) |
| Service | Com, PduR, CanTp, Dcm, Crc; (phase 5: Dem, NvM, MemIf, Fee) | AUTOSAR (đơn giản hóa) |
| ECU Abstraction | CanIf, IoHwAb | AUTOSAR |
| MCAL | Mcu, Port, Dio, Gpt, Wdg, Can, Fls, Spi | AUTOSAR |
| CDD | Cdd_Bmp280, Cdd_Ina219 + Cdd_Ina219_I2c | **Project-specific** |
| Khác | BootIf, register map, startup | Project-specific |

Đơn giản hóa so với SWS: Spi Level 0 (1 hàm transfer đồng bộ), Com signal byte-aligned không có update-bit/filter, RTE tĩnh không có generator, PduR chỉ route diag (Com gọi CanIf trực tiếp).

### Sensor
- **MCU1/MCU3**: 2 BMP280 trên SPI1 → Spi + Dio → Cdd_Bmp280 → RTE → SWC. Lúc init kéo CS cả 2 con xuống 1 lần để cả 2 vào chế độ SPI. Chấp nhận chip ID 0x58 / 0x60. Normal mode, T x1, P x4, IIR x4, standby 125 ms.
  IR LM393 PB7 → Dio → IoHwAb (debounce 3 × 10 ms) → RTE → SWC.
- **MCU2**: INA219 0x40, shunt 0.1 Ω, cal 4096, LSB 0.1 mA / 2 mW → I2C HW access trong CDD → RTE → SWC. I2C có bus recovery 9 xung SCL.
- Phát hiện lỗi: BMP280 đọc chip ID mỗi chu kỳ; INA219 đọc lại thanh ghi calibration mỗi chu kỳ. Sensor không sẵn sàng → valid = 0, SWC thử init lại mỗi 1 s. (Phase 5: báo Dem.)

### LED
- App: tắt khi bình thường, sáng liên tục khi CAN init lỗi, nháy 2 s khi có DTC active. Bootloader: đảo 500 ms.

### UDS App
- 10 (01/02/03), 11, 22, 3E. Phase 5: 14, 19. **Phase 9: 23** (`Services/Dcm_Mem.c`, đọc firmware để ESP32 sao lưu). DID: xem `80_CAN_UDS_CONTRACT.md` §8.

### Interaction
- OTA Flag: App ghi khi 10 02. App Header: chỉ đọc (version). DTC Storage: phase 5. Bootloader: App không ghi được (Fls window).
