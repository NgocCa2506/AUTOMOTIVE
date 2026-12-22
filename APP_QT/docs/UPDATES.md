# Cập nhật phần mềm và menu ổ khóa (phase 9)

Code: `src/updatecontroller.*` (QML: `updateCenter`), quy tắc `src/core/UpdateText.*` (unit test `tests/core`),
QML `qml/App/Components/LockMenu.qml`, `UpdateProgressOverlay.qml`, nút trong `VehicleNotifications.qml`.
Phía xe: `../../ESP32/docs/STM32_OTA.md`.

## Thông báo "Có bản cập nhật MCUx vX.Y.Z"
| Trạng thái | Dòng phụ | Nút |
|---|---|---|
| Chờ quyết định | "Đang chạy v1.4.2 · chạm để chấp nhận / từ chối" (vàng) | **Chấp nhận**, **Từ chối** |
| Đã chấp nhận, đang tải | "Đang tải..." | Từ chối |
| Đã tải xong | "Đã tải xong · cập nhật khi tắt máy" (xanh) | Từ chối |
| Tải lỗi | "Tải thất bại" (đỏ) | Từ chối, **Tải lại** |
| Đã từ chối | "Đã từ chối · sẽ nhắc lại lần khởi động sau" | Chấp nhận |

Chấp nhận / Từ chối đều hỏi lại **"Có / Không"** trên thẻ. Không kết nối / đang cập nhật → không có nút.

## Menu ổ khóa (bấm biểu tượng ổ khóa ở trang xe)
| Xe đang chạy | Xe đang tắt | Không kết nối |
|---|---|---|
| Khóa / Mở cửa · Tắt máy · Cập nhật và tắt máy* · Cập nhật và khởi động lại* | Khởi động xe · (2 mục cập nhật*) | chỉ Khóa / Mở cửa + "Không kết nối với xe" |

\* chỉ khi có bản đã chấp nhận + tải xong + xe có bản sao lưu. Pin < 30 % → mục mờ + "Pin yếu – không thể cập nhật".
Tắt máy / cập nhật hỏi "Có / Không". Lỗi từ xe (vd "Đang cập nhật, vui lòng chờ") hiện dưới menu.
Khóa / Mở cửa giữ nguyên hiệu ứng nháy gương 2 lần như trước (trước phase 9 bấm ổ khóa là khóa ngay).

## Màn tiến trình
- Phủ **toàn bộ app**, chặn mọi thao tác, không có nút hủy: "MCU1 · Đang nạp firmware", thanh %, lời nhắc không tắt nguồn.
- Xong "Cập nhật và tắt máy" → kết quả từng ECU (xanh: thành công; vàng: thất bại – đã khôi phục bản cũ / bản cũ vẫn chạy / cần bảo dưỡng) → nút **Đóng**.
- "Cập nhật và khởi động lại" → "Đang khởi động lại hệ thống..." → sau 1.5 s app **tự chạy lại chính nó** (`QProcess::startDetached` + thoát),
  ESP32 reset, ECU khởi động lại, app tự kết nối lại. Chạy app bằng `run_smartuidesign_safe.sh` thì lần chạy lại dùng trực tiếp file
  `smartuidesign` (cùng tham số); biến môi trường của shell được giữ.

## Kết quả cập nhật trong danh sách thông báo
| `result` | Tiêu đề | Dòng phụ |
|---|---|---|
| updated | Cập nhật MCUx thành công | Phiên bản x.y.z |
| restored | Cập nhật MCUx thất bại | Đã khôi phục bản x.y.z |
| kept | Cập nhật MCUx thất bại | lý do / "Phiên bản cũ vẫn chạy" |
| service | MCUx cần bảo dưỡng | Cập nhật và khôi phục đều lỗi |
