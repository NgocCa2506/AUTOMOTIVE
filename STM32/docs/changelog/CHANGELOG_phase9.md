## CHANGELOG phase 9

### STM32
- Mới `Services/Dcm_Mem.*`: UDS 0x23 (Extended, vùng App Header + App, ≤ 256 B). `Config/Dcm_Cfg_App.c` thêm 0x23.
- `Bootloader/Boot_Main.c`, `Boot_Ctrl.*`: **boot window 100 ms** (`BOOT_WINDOW_MS`, `Boot_WindowHold`) trước khi nhảy App.
- Test: `test_dem.c` +11 case 0x23; `cosim/cosim_update.cpp` (mới, 28 case × 3 ECU, mô phỏng boot window); cosim app +4 case.
- docs 00, 10, 40, 60, 70, 80.

### ESP32
- Mới: `Swc_UpdateManager`, `Update_Logic`, `DiagTester_Backup`, `Infra/UpdateCatalog`, `Infra/InfraApi.h`, `test_update_logic.cpp`.
- `DiagTester_OtaFlasher`: `IPowerControl`, `forceBoot()` (ngắt relay + 10 02 trong boot window).
- `Notification_Logic`: `KIND_UPDATE`, `setUpdate`, `removeUpdate`, `addOtaResult` (4 mã). `Swc_Notification`: hàng đợi sự kiện (SchM).
- `SupabasePoller`: chỉ `fetchCatalog()` (bỏ tự tải theo flag). `FirmwareDownloader::downloadTo`. `FirmwareStore` ghi / đổi tên / xóa.
- `Swc_IviGateway`: `updates`, `powerSeq`, `updateDecision`, `updateRetry`, `powerAction`, `GET /api/updates`.
- `Swc_PowerManager`: hoãn tắt nguồn khi chuỗi cập nhật chạy. `EcuM_Reset`. `Gw_Cfg.h` `GW_UPD_*`.
- **`partitions.csv`**: SPIFFS 2.06 MB, bỏ `app1`.

### APP_QT
- Mới: `src/core/UpdateText.*`, `src/updatecontroller.*`, `LockMenu.qml`, `MenuButton.qml`, `UpdateProgressOverlay.qml`, `docs/UPDATES.md`.
- `ControlPage.qml`: ổ khóa mở menu. `AppShell.qml`: màn tiến trình. `VehicleNotifications.qml`: nút cập nhật.
- `NotificationController`: loại `update`, kết quả OTA 4 mức. `Esp32Controller`: `updatesReceived`, `powerSeqReceived`.

### WEBSITE
- `admin.html` / `database.js`: chọn ECU, kiểm tên file / version, Ẩn / Hiện lại thay cho Xóa, bỏ "Gửi ESP32".
- `user.html`: không hiện bản đã ẩn. Mới: `supabase_phase9.sql`, `test_database.js`.
