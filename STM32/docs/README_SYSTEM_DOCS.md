# Tài liệu hệ thống (contract chung STM32 – ESP32 – Qt)

> Bộ tài liệu đánh số 00–80 là **contract** của cả hệ thống, đặt trong `STM32/docs/`.
> ESP32, APP_QT, WEBSITE có tài liệu riêng trong `<dự án>/docs/` và tham chiếu về đây.
> Tiến độ chung: `../../PROGRESS.md`. Lịch sử thay đổi theo phase: `changelog/`.

| File | Nội dung |
|---|---|
| 00_SYSTEM_CONTRACT | Phần cứng, pin map, memory map, UDS, nguyên tắc AUTOSAR, thay đổi v3 |
| 10_BOOTLOADER_16KB | Bootloader, trình tự lập trình, rời Programming |
| 20_OTA_FLAG_1KB | OTA Flag |
| 30_APP_HEADER_1KB | App Header (đầu file OTA) |
| 40_APPLICATION_44KB | Application AUTOSAR (sensor, Com, RTE, SWC) |
| 50_DTC_STORAGE_2KB | Dem / NvM / Fee, danh sách DTC, timestamp |
| 60_ESP32_GATEWAY | Vai trò ESP32 (chi tiết: `ESP32/docs/`) |
| 70_IVI | App Qt (chi tiết: `APP_QT/docs/`) |
| 80_CAN_UDS_CONTRACT | CAN ID, frame, ISO-TP, UDS, trình tự OTA |

---
## System Design Context Pack

> Cập nhật: 2026-12-02 (v2).

Bộ tài liệu này dùng làm **context contract** cho AI/người phát triển. Khi bắt đầu một cuộc trò chuyện hoặc task mới, nên cung cấp 00_SYSTEM_CONTRACT.md, PROGRESS.md cùng file của subsystem/partition đang làm.

### File index
- 00_SYSTEM_CONTRACT.md: các quyết định hệ thống bắt buộc phải thống nhất (gồm pin map).
- 10_BOOTLOADER_16KB.md: phạm vi và invariant của Bootloader.
- 20_OTA_FLAG_1KB.md: format/flow OTA Flag.
- 30_APP_HEADER_1KB.md: App Header và quy trình tạo package.
- 40_APPLICATION_44KB.md: phạm vi AUTOSAR Application, 3 build variants, DID.
- 50_DTC_STORAGE_2KB.md: persistent DTC storage, danh sách DTC.
- 60_ESP32_GATEWAY.md: UDS Tester, OTA, time sync, power management.
- 70_IVI.md: UI/diagnostic/OTA/power contract, bảng DTC mapping.
- **80_CAN_UDS_CONTRACT.md**: CAN ID, frame, ISO-TP, trình tự UDS byte-level (STM32 <-> ESP32). **[v2 - mới]**
- **PROGRESS.md**: tiến độ, phân chia phiên, việc tiếp theo. **[v2 - mới]**
- CHANGELOG_v2.md: những gì thay đổi so với v1 và ảnh hưởng tới code.

### Quy tắc sử dụng với AI
- Luôn đọc 00_SYSTEM_CONTRACT.md và PROGRESS.md trước.
- Đọc file subsystem đang thay đổi.
- Nếu thay đổi interface giữa 2 subsystem, phải cập nhật cả 2 file và System Contract nếu thay đổi là global.
- Không tự thay đổi memory address, pin map, CAN ID, UDS SID, ECU count, sensor allocation, App max size hoặc DTC record format mà không cập nhật contract.
- Module được gọi là AUTOSAR phải dựa trên AUTOSAR Classic SWS; thành phần ngoài chuẩn phải ghi rõ project-specific/CDD.
- Nếu một chi tiết chưa được tài liệu chốt, ghi TBD thay vì tự giả định như quyết định chính thức.
- Hỏi và chốt các điểm TBD của phiên trước khi code phiên đó.

### Trạng thái hiện tại
- Architecture-level đã chốt.
- Interface STM32 <-> ESP32 đã có đề xuất byte-level (80), chờ Ca xác nhận CAN ID.
- Code STM32: đang theo 5 phiên (xem PROGRESS.md).
