# WEBSITE – Web dashboard (Firmware Manager) của dự án Auto

Trang web chạy trên **PC / hosting tĩnh** (không nạp vào ESP32). Dùng Supabase lưu file firmware và gọi HTTP API
của ESP32 (`http://esp32firmware.local` hoặc IP, nhập trong trang admin).

## Chạy
```bash
cd WEBSITE
python3 -m http.server 8080        # rồi mở http://localhost:8080/login.html
```
(hoặc Live Server của VS Code). Máy tính và ESP32 phải cùng mạng Wi-Fi.

**Phase 9 – chạy 1 lần** `supabase_phase9.sql` trong SQL editor của Supabase (thêm cột `ecu`, `hidden`).

## File
| File | Vai trò |
|---|---|
| `login.html`, `auth.js` | Đăng nhập |
| `user.html` | Người dùng: xem / tải firmware (không hiện bản đã ẩn) |
| `admin.html` | Quản trị: upload (chọn **ECU**, version), **Ẩn / Hiện lại** bản cũ, file SPIFFS của ESP32, cập nhật tay STM32 qua CAN |
| `database.js` | Supabase client (key **publishable**, được phép công khai) + hàm kiểm tên file / version |
| `supabase_phase9.sql` | Migration phase 9 |
| `styles.css` | Giao diện |
| `check_js.py`, `test_database.js` | Test: cú pháp mọi JS / `<script>` + 12 case hàm upload (`python3 check_js.py`, cần Node.js) |

## Phát hành firmware cho STM32 (phase 9)
1. `make ECU=1 TESTER=0 VERSION=1.0.1` (thư mục `../STM32`) → `ota_mcu1_v1.0.1.bin`.
2. Trang admin → chọn file → ECU tự nhận từ tên (hoặc chọn) → version để trống (lấy từ tên) → **Đẩy lên Supabase**.
   Tên file và ECU / version nhập tay phải khớp, nếu không trang từ chối.
3. ≤ 30 s xe báo "Có bản cập nhật" nếu version mới hơn bản đang chạy. Người dùng chấp nhận / từ chối trên app Qt.
4. Bản cũ: bấm **Ẩn** (không xóa) – xe không đề xuất nữa nhưng vẫn dùng để khôi phục khi cần.

Thay đổi phase 9: bỏ nút "Gửi ESP32" (cột `flag` không còn làm ESP32 tự tải), nút Xóa → Ẩn / Hiện lại.
API ESP32: `../ESP32/docs/GATEWAY_API.md`. Quy trình cập nhật: `../ESP32/docs/STM32_OTA.md`.
