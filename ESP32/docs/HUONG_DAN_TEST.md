# Hướng dẫn test ESP32 gateway + 3 ECU

Chuẩn bị: 3 Blue Pill nạp `../STM32` (`make ECU=n TESTER=0 flash`), 4 module SN65HVD230, relay, ESP32.
`lib/Config/src/Gw_Secrets.h` (copy từ `Gw_Secrets.example.h`). `pio run -t upload`, `pio device monitor`.

1. Log: `[EcuM] Can 500 kbit/s ... OK`, `=== RUN ===`. `GET /api/ecus` → 3 ECU `online`, có `version`.
2. `GET /api/sensors`: nhiệt/áp (MCU1/3), INA219 (MCU2), IR đổi khi che tay.
3. Chờ `timeSynced: true`. Rút CS BMP280 #2 của MCU1 ~1 s → `GET /api/dtc?ecu=1`: `B1120-13`, `firstTime` = giờ hiện tại.
   `POST /api/dtc/clear {"ecu":1}` → hết DTC.
4. OTA: upload `ota_mcu1_v1.0.1.bin` (version `mcu1-1.0.1`) → dashboard → chọn MCU1 → Bắt đầu.
   Xong: `GET /api/ecu/info?ecu=1` → `appVersion 1.0.1`. DTC không bị xóa.
5. `POST /api/vehicle-state {"state":"RUNNING"}` → update trả 403.
6. Rút CANH lúc `writing` → `failed`, MCU1 LED 10 Hz. Cắm lại, cập nhật lại → OK.
7. `POST /api/power {"on":false}` lúc OTA → `powerOffPending: true`, relay tắt sau khi OTA xong.
8. App Qt cắm USB (đóng `pio device monitor` trước) → lock/light/warning chạy như cũ, IP hiện ở dòng trạng thái.

## Phase 7
9. Rút USB rồi cắm lại khi app đang chạy → trong ~2–4 s app hết "Không kết nối với xe" (ESP32 reset khi mở cổng → `hello` → `sync`).
10. Rút dây CAN của MCU2 → pin trên app về giá trị mặc định sau ≤ 3 s cập nhật, `GET /api/vehicle` → `battery.valid:false`.
11. Nguồn 3S: 12.6 V → 100 % xanh; ~11.4 V → 40 % trắng; < ~11.2 V (3.73 V/cell) → < 20 % đỏ + "Pin yếu".
12. Cắm sạc (dòng vào pin > 50 mA) → sau 10 s "Đang sạc" xanh; rút sạc → hết sau 3 s.
13. Che IR MCU1 → gương trái sáng; MCU3 → gương phải. Bấm ! → cả 2 nháy, che IR không làm đổi nháy.
14. Rút CS BMP280 #2 của MCU1 → bánh trước phải nháy; bảng lốp ghi "Lỗi cảm biến".
15. Đổi theme / ngưỡng lốp trên app → tắt nguồn ESP32, bật lại → app nhận lại đúng setting.

## Phase 8
16. Bóp / làm giảm áp BMP280 #2 của MCU1 dưới 95 kPa ~1 s → bánh trước phải nháy, thông báo "Áp suất lốp thấp — Lốp trước phải" (chưa đọc).
17. Bấm thông báo → trang chi tiết: mã B1142-16, số lần, thời gian đầu / cuối, giá trị lúc lỗi. Trả áp suất > 97 kPa → "Đã hết", bánh hết nháy.
18. Trang chi tiết → "Xóa lỗi MCU1" → bấm lần nữa → thông báo DTC của MCU1 biến mất, `GET /api/dtc?ecu=1` rỗng.
19. Rút dây CAN MCU3 (relay bật) > 2 s → "MCU3 mất kết nối"; cắm lại → "Đã kết nối lại".
20. Tắt Wi-Fi router, cắm app Qt → tạo DTC → thời gian vẫn đúng giờ PC (`system.timeSource = "ivi"`).
21. Tạo > 10 thông báo → danh sách giữ 10; tắt / bật ESP32 → danh sách và trạng thái đã đọc còn nguyên.

## Phase 9
22. Chạy `../WEBSITE/supabase_phase9.sql`. Nạp ESP32 (phân vùng mới → SPIFFS bị format, mất file cũ là bình thường).
23. Sau ~10 s: log `[UpdateManager] backup MCUx (0x23): OK` cho cả 3 ECU, `GET /api/updates` → `backup:true`.
24. Upload `ota_mcu1_v1.0.1.bin` trên web (ECU tự nhận) → ≤ 30 s app có thông báo "Có bản cập nhật MCU1 v1.0.1".
25. Từ chối → hỏi Có/Không → Có → "Đã từ chối". Tắt/bật ESP32 → đề xuất xuất hiện lại.
26. Chấp nhận → Có → "Đang tải..." → "Đã tải xong". Ổ khóa → "Cập nhật và tắt máy" → Có → màn tiến trình
    (Vào chế độ nạp, Xóa bộ nhớ, Đang nạp, Chạy thử 10 giây) → kết quả "MCU1: Cập nhật thành công (v1.0.1)" → relay tắt.
27. "Khởi động xe" → MCU1 chạy 1.0.1, đề xuất biến mất, thông báo "Cập nhật MCU1 thành công".
28. Rút dây CANH lúc "Đang nạp" ~5 s rồi cắm lại → thử lại → thành công hoặc "Đã khôi phục bản 1.0.0"; MCU1 **không** nằm ở LED 10 Hz.
29. Upload 1 bản cố ý treo (vd App có `for(;;){}` đầu `main`, version 1.0.2) → cập nhật → "Thất bại – đã khôi phục bản cũ"
    (log: ngắt relay, bắt boot window).
30. Pin < 30 % → menu ổ khóa: 2 mục cập nhật mờ + "Pin yếu – không thể cập nhật".
31. "Cập nhật và khởi động lại" → relay tắt, ESP32 reset, app Qt tự đóng và mở lại, xe RUNNING.
32. Rút nguồn ESP32 lúc đang nạp → cấp lại → sau ~3 s ESP32 tự nạp lại backup ("Đã khôi phục khi khởi động").
