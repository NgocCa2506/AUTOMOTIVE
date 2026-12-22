## 70 - IVI Contract

> v4 (phase 7). App Qt (Qt 5.12.2, QML) chạy trên **Ubuntu**, nối ESP32 qua **USB-Serial JSON** (CP2102, 115200).
> Giao thức: `ESP32/docs/GATEWAY_API.md` §2. Chi tiết app: `APP_QT/README.md`, `APP_QT/docs/`.

### Kết nối
- Chọn cổng theo VID/PID CP2102 `10C4:EA60` (hoặc biến `SMARTUI_ESP32_PORT`). Không mở nhầm ST-Link / USB-UART khác.
- "Đã kết nối" = nhận JSON hợp lệ trong 3 s. Không có → hiện **"Không kết nối với xe"**, app chạy giá trị mặc định.
- User Ubuntu phải ở nhóm `dialout`.

### Hiển thị (phase 7, đã làm)
| Mục | Quy tắc |
|---|---|
| Pin | % từ ESP32 (3S Li-ion). < 20 % đỏ + "Pin yếu", > 90 % xanh lá, còn lại trắng; đang sạc: "Đang sạc" + xanh lá |
| Lốp | kPa thật của BMP280. Đỏ < 95, vàng 95–99, bình thường ≥ 99 (chỉnh trong Settings). Lỗi cảm biến → nháy bánh. Bấm lốp → bảng 4 lốp (kPa, °C, ECU, trạng thái) |
| Gương | IR MCU1 → gương trái, MCU3 → phải. Ưu tiên: cảnh báo (!) > khóa/mở (nháy 2 lần) > IR (sáng liên tục) |
| Setting | Toàn bộ lưu NVS ESP32, có hiệu lực ngay (`APP_QT/docs/SETTINGS.md`) |

### Kế hoạch đã chốt
- **Phase 8 (đã làm)**: thông báo dạng danh sách + trang chi tiết (lỗi cảm biến đang lỗi / đã hết, áp suất lốp thấp, pin yếu, MCU mất kết nối, kết quả OTA), lưu 10 cái trong ESP32, đã đọc / chưa đọc, xóa lỗi từ trang chi tiết — `APP_QT/docs/NOTIFICATIONS.md`. Bánh nháy khi có DTC cảm biến **hoặc** DTC áp suất thấp.
- **Phase 9 (đã làm)**: icon ổ khóa mở menu (Khóa/Mở cửa, Tắt máy, Cập nhật và tắt máy, Cập nhật và khởi động lại, Khởi động xe);
  thông báo "Có bản cập nhật" với **Chấp nhận / Từ chối** (cả hai hỏi "Có / Không"); màn tiến trình phủ toàn app, không hủy được;
  pin < 30 % → mục cập nhật bị khóa "Pin yếu – không thể cập nhật"; "Cập nhật và khởi động lại" → app tự khởi động lại —
  `APP_QT/docs/UPDATES.md`, `ESP32/docs/STM32_OTA.md`.
