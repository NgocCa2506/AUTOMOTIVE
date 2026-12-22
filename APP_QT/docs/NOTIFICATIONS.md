# Thông báo (phase 8 – đã làm)

Danh sách do **ESP32 giữ** (10 cái, NVS, đã đọc / chưa đọc) – app chỉ hiển thị và gửi lệnh.
Protocol: `../../ESP32/docs/GATEWAY_API.md` §2.4. Code: `src/notificationcontroller.*`, `src/core/NotificationText.*`,
`qml/App/Components/VehicleNotifications.qml`.

## Giao diện (thẻ "Thông báo" ở trang xe, thay phần giả lập "Sensor Error — Rear Left Tire")
| Màn | Nội dung |
|---|---|
| Tóm tắt | "Thông báo" + số chưa đọc (đỏ), thông báo mới nhất (màu theo mức), dòng phụ + giờ, "Xem tất cả (n)". Chưa kết nối → "Không kết nối với xe" |
| Danh sách | mới nhất trước, chấm xanh = chưa đọc, viền màu theo mức, "Đọc hết", cuộn được |
| Chi tiết | bấm 1 mục → đánh dấu đã đọc; các dòng nhãn / giá trị; nút **Xóa lỗi MCUx** (DTC, bấm 2 lần để xác nhận, UDS 14 FFFFFF) hoặc **Xóa thông báo** |

Trang "Notifications" ở thanh bên cũng hiện cùng danh sách (trên phần dữ liệu mẫu của giao diện gốc).

## Loại thông báo
| Loại | Tiêu đề | Mức | Chi tiết |
|---|---|---|---|
| DTC đang lỗi / đã hết | "Áp suất lốp thấp — Lốp trước phải", dòng phụ "B1142-16 · Đang lỗi" | đỏ / xám | mã, tên, vị trí, trạng thái, số lần, lần đầu, lần gần nhất, giá trị lúc lỗi (freeze frame), mô tả |
| Pin yếu | "Pin yếu (18%)" | vàng | mức pin, trạng thái, giờ, mô tả |
| MCU mất kết nối | "MCU3 mất kết nối" | đỏ / xám | trạng thái, giờ |
| Kết quả OTA | "Cập nhật MCU1 thành công / thất bại" | xanh / đỏ | phiên bản, chi tiết, giờ |

Thời gian `null` → "Không rõ thời gian". Giờ hiển thị theo múi giờ của PC.

## Danh mục DTC trên IVI (`NotificationText::dtcInfo`)
| DTC | Tên | Vị trí |
|---|---|---|
| B1110-13 / B1120-13 | Lỗi cảm biến áp suất lốp | lốp theo ECU + #1/#2 |
| B1130-98 | Nhiệt độ lốp cao | cụm lốp trước (MCU1) / sau (MCU3) |
| B1141-16 / B1142-16 | Áp suất lốp thấp (< 95 kPa) | lốp theo ECU + #1/#2 |
| B1210-13 | Lỗi cảm biến pin | MCU2 |
| B1220-19 | Dòng điện pin quá lớn | MCU2 |
| B1230-16 | Điện áp pin thấp (< 9.6 V) | MCU2 |
| U0073-88 | Lỗi bus CAN (bus-off) | ECU báo lỗi |
| khác | "Mã lỗi Xxxxx-xx" | ECU |

## Liên quan
- Bánh xe **nháy** khi DTC cảm biến **hoặc** DTC áp suất thấp của lốp đó đang lỗi (`tires[i].blink`).
- App gửi giờ PC cho ESP32 (`setTime`) khi kết nối và mỗi 60 s → DTC có giờ đúng cả khi ESP32 không có Wi-Fi.
- Phase 9: loại **"Có bản cập nhật"** với nút Chấp nhận / Từ chối / Tải lại và kết quả OTA 4 mức – `UPDATES.md`.
