# Dữ liệu xe trên app (phase 7)

Nguồn: dòng `{"type":"vehicle"}` của ESP32 mỗi 250 ms (`../../ESP32/docs/GATEWAY_API.md` §2.3).
Quy tắc hiển thị: `src/core/VehicleLogic.cpp` (có unit test `tests/core`).

## Pin (INA219 – MCU2, 3S Li-ion)
| Điều kiện | Hiển thị |
|---|---|
| Đang sạc (ESP32 báo `charging`) | `xx%` **xanh lá** + "Đang sạc" |
| < 20 % | `xx%` **đỏ** + "Pin yếu" (thông báo vào danh sách ở phase 8) |
| > 90 % | **xanh lá** |
| 20–90 % | trắng (theme sáng: màu chữ chính) |
| Không kết nối / INA219 lỗi | giá trị mặc định của giao diện (78 %) + băng "Không kết nối với xe" |

% và trạng thái sạc do **ESP32** tính (đường cong xả, lọc điện áp, dòng ≤ −50 mA trong 10 s); app chỉ hiển thị.
Màn Energy / widget Home dùng cùng giá trị (`vehicleControls.batteryLevel`, `charging`).

## Lốp (BMP280)
| Bánh | Nguồn |
|---|---|
| Trước trái / phải | MCU1 BMP280 #1 / #2 |
| Sau trái / phải | MCU3 BMP280 #1 / #2 |

| Mức | Điều kiện (mặc định, chỉnh trong Settings 80–110 kPa) | Màu |
|---|---|---|
| đỏ | < 95 kPa | `#CB2020` |
| vàng | 95 – 99 kPa | `#FFB800` |
| bình thường | ≥ 99 kPa | màu mặc định của thiết kế |
| không dữ liệu | ECU offline / sensor không hợp lệ | xám, "--" |

- DTC của lốp → **bánh nháy** 400 ms: lỗi cảm biến (`fault`) **hoặc** DTC áp suất thấp < 95 kPa (`lowDtc`, phase 8).
  Màu theo ngưỡng Settings và DTC (cố định 95 / 97 kPa trong STM32) là 2 việc riêng.
- Bấm bánh → bảng 4 lốp: kPa (1 số lẻ), °C, "MCUx #y", "Lỗi cảm biến" / "Không có dữ liệu"; bánh đang chọn có dấu ▸.
- Ngưỡng luôn hợp lệ: 30–120 kPa, vàng > đỏ (tự sửa nếu kéo sai).

## Gương (IR LM393)
- MCU1 → gương **trái**, MCU3 → gương **phải**; có vật trong khoảng cách (chỉnh biến trở trên module) → gương sáng liên tục.
- Ưu tiên: nút cảnh báo **!** (nháy liên tục) > khóa/mở (nháy 2 lần) > IR.

## Kết nối
- Có JSON hợp lệ trong 3 s → đã kết nối; dòng trạng thái hiện IP ESP32.
- Cổng mở nhưng chưa có dữ liệu → "ESP32: ttyUSB0 - đang chờ dữ liệu..."; không có cổng → "Không kết nối với xe".
