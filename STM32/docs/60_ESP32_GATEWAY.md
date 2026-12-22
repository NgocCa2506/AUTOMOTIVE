## 60 - ESP32 Gateway

> v4 (phase 6b): ESP32 viết lại theo **AUTOSAR Classic phân lớp**. Chi tiết: `ESP32_Gateway/docs/ARCHITECTURE.md`.

### Vai trò
UDS tester cho 3 ECU (OTA, DTC, info) · time master (0x6F0, NTP) · thu frame chu kỳ · relay nguồn ECU + vehicle state ·
gateway cho IVI (HTTP + USB-Serial) và web dashboard (Supabase).

### Lớp
| Lớp | Module |
|---|---|
| MCAL | Can (TWAI), Dio, Port, Gpt* |
| ECU Abstraction | CanIf, IoHwAb |
| Services | Com, StbM, TimeSync*, EcuM |
| CDD | Cdd_DiagTester* (ISO-TP + UDS client, OtaFlasher, DTC/info) |
| RTE | Rte (tĩnh), SchM |
| SWC | Swc_OtaManager, Swc_DiagManager, Swc_PowerManager, Swc_IviGateway |
| Ngoài AUTOSAR | Infra: WebHost, WiFi, SPIFFS, FileManager, FirmwareStore, Supabase |
\* project-specific

### Quy tắc
- 1 task BSW đọc CAN, CanIf định tuyến theo bảng. 1 phiên UDS tại một thời điểm (DTC/info trong lúc OTA → busy).
- OTA chỉ khi STOPPED + relay ON; tắt nguồn trong OTA → hoãn. Thành công chỉ khi App mới trả đúng version.
- Wi-Fi không chặn khởi động; secrets trong `lib/Config/src/Gw_Secrets.h` (gitignore).

### Kiểm chứng
`Test_Host/cosim`: code ESP32 thật ghép code STM32 thật trên PC, 3 ECU × 43 case. Chưa build PlatformIO, chưa test board.


### Phase 7 (đã làm)
- `Swc_VehicleData`: pin % (3S, lọc điện áp, phát hiện sạc: dòng ≤ −50 mA trong 10 s, nhả sau 3 s), 4 lốp, 2 gương.
- `Swc_IviGateway`: protocol Qt v2 (`{"type":"vehicle"}` mỗi 250 ms, `{"type":"settings"}`, `setSettings`, `hello`), settings lưu NVS (debounce 1 s).
- Wi-Fi **không chặn** khởi động: link Qt chạy ngay sau boot; mDNS bật khi có Wi-Fi.
- HTTP thêm `GET /api/vehicle`, `GET /api/settings`.

### Phase 8 (đã làm)
- `Swc_Notification` (+ `Notification_Logic`): frame status đổi → 500 ms → đọc DTC (UDS 19) → 1 thông báo / DTC; pin < 20 % trong 5 s; MCU mất CAN > 2 s khi đang cấp nguồn và không OTA; kết quả OTA. 10 cái, NVS (debounce 1 s).
- `StbM`: nguồn giờ thứ 2 = đồng hồ PC (Qt gửi `setTime`), ưu tiên NTP > IVI > none.
- Protocol Qt: `{"type":"notifications"}`, `notifRead`, `notifReadAll`, `notifDelete`, `setTime`; `clearDtc` xóa luôn thông báo DTC. HTTP `GET /api/notifications`.

### Phase 9 (đã làm)
- `Swc_UpdateManager` (task "swc-upd"): danh mục Supabase 30 s, đề xuất bản mới, Chấp nhận / Từ chối, tải + kiểm tra,
  sao lưu firmware đang chạy bằng UDS 0x23, chuỗi "Cập nhật và tắt máy / khởi động lại", phục hồi lúc khởi động.
- `Update_Logic` (C++ thuần): thử lại 2 lần, không thử lại khi App mới không chạy, chạy thử 10 s, khôi phục bản sao lưu.
- `OtaFlasher`: ECU im lặng → ngắt relay + bắt boot window. `DiagTester_Backup`: đọc 0x23.
- Infra: `UpdateCatalog`, `InfraApi`, `FirmwareStore` ghi / đổi tên; SPIFFS 2.06 MB (bỏ `app1`, ESP32 không tự OTA).
- Thông báo: loại `update` (đề xuất), kết quả OTA 4 mức (updated / kept / restored / service).
- Chi tiết: `ESP32/docs/STM32_OTA.md`, protocol `ESP32/docs/GATEWAY_API.md` §2.5.
