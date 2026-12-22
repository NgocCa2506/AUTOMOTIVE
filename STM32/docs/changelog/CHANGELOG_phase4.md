## CHANGELOG phase 4 (2026-12-03)

| File | Thay đổi |
|---|---|
| MCAL/Spi.* | Mới: SPI1 master, mode 0, 4.5 MHz |
| ECUAL/Cdd_Bmp280.* | Mới: 2 BMP280, CS pulse cả 2 lúc init, ID 0x58/0x60, bù nhiệt/áp theo datasheet |
| ECUAL/Cdd_Ina219*.* | Mới: INA219 + I2C1 register-level (bus recovery, POS/ACK 2 byte) |
| ECUAL/IoHwAb.* | Mới: IR debounce 3 × 10 ms |
| Services/Com.*, Config/Com_Cfg.* | Mới: I-PDU/signal tĩnh, TX 100 ms |
| App/Rte.*, App/Swc_Sensor.* | Mới: RTE tĩnh + SWC |
| Config/CanIf_Cfg.* | + 3 TX PDU Com; + RX monitor cho self-test |
| Config/Port_Cfg.c | + SPI pins (App MCU1/3) |
| Config/Dcm_Cfg_App.c | + DID 0101, 0102, 0103, 0201 |
| Services/BootIf.* | + BootIf_ReadAppVersion |
| Platform/Stm32f103_Reg.h | + SPI1, I2C1 |
| App/App_Main.c | Scheduler 1/10/100 ms, init sensor |
| Test_Target/ (đổi tên từ Test_Phase3) | Tst_Script có custom check; App_SelfTest thêm bước 19–22; Tst_ComMon |
| Makefile | Chọn CDD theo ECU, `all-ecus` |
| docs/40, docs/80, PROGRESS | Cập nhật |
