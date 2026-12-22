## CHANGELOG phase 7

### Cấu trúc
- Gom thành 4 folder: `STM32` (Auto_STM32), `ESP32` (ESP32_Gateway), `WEBSITE` (web/ cũ), `APP_QT` (App_Qt). README chung + `PROGRESS.md` ở gốc, `run_all_tests.sh`.
- Tài liệu hệ thống 00–80 đầy đủ trong `STM32/docs` (00/10/20/30/40 lấy bản mới nhất từ các phase trước).

### STM32
- `Config/Ecu_Cfg.h`: thấp áp 9.6 V / 9.9 V (3S). Test_Host: INA219 mô phỏng 11.4 V, thêm case vùng trễ.
- `Test_Host/cosim`: thêm Swc_VehicleData ESP32 (pin %, sạc, lốp, gương); mặc định `ESP32_DIR=../../../ESP32`.

### ESP32
- Mới: `Swc_VehicleData`, `VehicleData_Logic`, `Swc_IviGateway_Settings`, `Infra/SettingsStore`, `test/host` (check + unit, stub Arduino, ArduinoJson 6.21.6).
- `Swc_IviGateway_Serial`: protocol v2 (`hello`, `state`, `settings`, `vehicle`, `setSettings`), buffer 2300 B.
- `EcuM`: Wi-Fi non-blocking, mDNS khi có mạng, Serial RX 4 KB. HTTP `/api/vehicle`, `/api/settings`.
- `FirmwareDownloader`: sửa so sánh size −1 (chunked).

### APP_QT
- Mới: `src/core/` (VehicleLogic, LinkProtocol), `VehicleDataController`, `SettingsSync`, `tests/`.
- Viết lại `Esp32Controller` (CP2102, DTR/RTS, sync lặp, watchdog, framer, warnState).
- `AppBackend`: bỏ QSettings, thêm `setHomeWidgetLists`.
- QML: ControlPage (warning fix, gương trái/phải, dot lốp + nháy, pin, banner), tire panel, Settings ngưỡng lốp, TiresHomeWidget.
- Bỏ `esp32_firmware/`, file build, binary, `.pro.user`.
