## CHANGELOG phase 8

### STM32
- `Config/Ecu_Cfg.h`: `APP_LOWPRESS_SET_PA` 95000 / `APP_LOWPRESS_CLR_PA` 97000.
- `Config/Dem_Cfg.*`: event 4/5 = 0x914116 / 0x914216 (MCU1/3). `Config/NvM_Cfg.*`: 6 block (0x0014, 0x0015).
- `Services/Dem.*`: `Dem_GetEventFailed()`. `App/Rte.*`: `Rte_Call_Dem_GetEventFailed()`.
- `App/Swc_Sensor.*`: báo DTC áp suất thấp; status byte 6 bit2/3.
- `Test_Host`: `sim_bmp_set_adc_p`, 10 case áp suất thấp, `check_target.sh` (342 lần biên dịch).
- `Test_Host/cosim`: thông báo (DTC, áp suất thấp, pin yếu, MCU mất kết nối); khóa UDS mô phỏng như mutex.

### ESP32
- Mới: `Swc_Notification`, `Notification_Logic`, `test/host/test_notification_logic.cpp`.
- `StbM`: giờ IVI (`StbM_SetIviTime`, `StbM_GetSource`). `SettingsStore`: blob.
- `Rte`: thông báo, `Rte_Call_StbM_SetIviTime`, `Rte_SystemStatusType.timeSource`, `Rte_TireType.lowPressure`.
- `Swc_IviGateway`: `notifications`, `notifRead/ReadAll/Delete`, `setTime`, `clearDtc` → xóa thông báo; HTTP `/api/notifications`.
- `Gw_Cfg.h`: `GW_NOTIF_*`, `GW_IVI_TIME_RESEND_MS`.

### APP_QT
- Mới: `src/core/NotificationText.*`, `src/notificationcontroller.*`, `qml/App/Components/VehicleNotifications.qml`.
- `Esp32Controller`: `notificationsReceived`, gửi `setTime`. `VehicleDataController`: `lowDtc`, `blink`.
- `ControlPage.qml`: thẻ thông báo thật, bỏ phần giả lập; `RamonVehiclePartPanel`, `TiresHomeWidget`, `NotificationsPage`.
- Context property mới: `notificationCenter`.
