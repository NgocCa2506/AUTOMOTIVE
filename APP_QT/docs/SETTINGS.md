# Setting lưu trong ESP32 (phase 7)

- **ESP32 là bản chuẩn**: khối JSON trong NVS (`Preferences` "ivi"/"settings", ≤ 2048 byte).
- Kết nối → ESP32 gửi `{"type":"settings","data":{…}}` → app áp dụng **ngay** (theme, widget, khí hậu…).
  `data: null` (ESP32 mới) → app gửi setting hiện tại lên.
- Đổi setting → có hiệu lực ngay trên app; 500 ms sau lần đổi cuối app gửi `{"cmd":"setSettings","data":{…cả khối…}}`;
  ESP32 giữ trong RAM ngay và ghi NVS 1 s sau (kéo thanh trượt chỉ ghi flash 1 lần).
- Trước khi nhận được setting của ESP32, app **không gửi** gì (giá trị mặc định không đè lên xe).
- **Không có ESP32** → app chạy **giá trị mặc định**, thay đổi lúc đó không được lưu (bị thay bằng bản của xe khi kết nối).
  QSettings cục bộ không còn dùng (`AppBackend::loadSettings`).

## Định dạng v1
```json
{"v":1,
 "app":{"darkTheme":true,"textureEnabled":true,"wifiOn":true,"autoLock":true,"driverAssist":true,"ecoMode":false,
        "homeWidgets":["weather","music","navigation"],"homeWidgetSizes":["large","small","small"],
        "homeTexture":"weather","driverProfile":"Adesh","themePreset":"Ambient Indigo"},
 "climate":{"driverTemp":22,"passengerTemp":22,"fanSpeed":0.5,"autoMode":true,"acOn":true,"defrostOn":false,"seatHeatOn":false},
 "quick":{"cellularOn":true,"bluetoothOn":true,"notificationsMuted":false,"hotspotOn":false,"volume":0.6,"brightness":0.8},
 "vehicle":{"tireRedKpa":95,"tireYellowKpa":99}}
```
Thêm setting mới: thêm vào `SettingsSync::collect()` và `apply()` (key thiếu trong bản cũ của xe → giữ giá trị hiện tại).
Khóa / đèn / cảnh báo **không** nằm trong khối này: có lệnh riêng `setLock/setLight/setWarning` (như v1).
