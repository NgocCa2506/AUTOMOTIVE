# Google Maps online trong Smart UI (Qt 5.12.2)

Bản này dùng `QtWebView`, không dùng `QtWebEngineQuick`.

## 1. Module Qt

`smartuidesign.pro` đã được đổi thành:

```pro
QT += core gui quick quickcontrols2 network qml svg webview
```

`main.cpp` gọi `QtWebView::initialize()` ngay sau khi tạo `QGuiApplication`, phù hợp với QtWebView 5.12.

## 2. API cần bật

Trong Google Cloud Console, bật tối thiểu:

- Maps JavaScript API
- Places API (để tìm kiếm/autocomplete địa điểm)

Chức năng tìm đường trong bản này dùng `DirectionsService` của Maps JavaScript API, nên không cần Roads API cho việc tính tuyến cơ bản.

## 3. Cấu hình API key

Mở:

```text
web/google_maps_config.js
```

Thay:

```js
window.SMARTUI_GOOGLE_MAPS_API_KEY = "YOUR_GOOGLE_MAPS_API_KEY";
```

bằng **API key mới** của bạn.

Không sử dụng lại key đã từng được gửi công khai trong cuộc trò chuyện.

## 4. Chạy project

Dùng Qt 5.12.2 GCC 64-bit của project để mở `smartuidesign.pro`, sau đó Clean/Rebuild.

Nếu terminal đang dùng `/usr/bin/qmake -> qtchooser`, có thể gọi qmake trực tiếp từ bộ Qt 5.12.2 của bạn thay vì qmake hệ thống.

## 5. Chức năng

### Tìm kiếm địa điểm

Nhập:

```text
Bệnh viện Đà Nẵng
Sân bay Đà Nẵng
Vincom Đà Nẵng
...
```

Chọn kết quả trong danh sách. Bản đồ sẽ di chuyển tới vị trí và đặt marker.

### Tìm đường

1. Nhập điểm đi.
2. Chọn một kết quả từ danh sách.
3. Nhập điểm đến.
4. Chọn Ô tô / Đi bộ / Xe đạp / Phương tiện công cộng.
5. Bấm `Tìm đường`.

Bản đồ sẽ vẽ tuyến và hiển thị khoảng cách, thời gian và tên tuyến.

Nút `Vị trí` có thể lấy vị trí hiện tại của máy nếu WebView/OS cho phép geolocation; vị trí đó được đặt làm điểm đi.

## 6. API-key restriction khi test desktop Qt

Bản demo đóng gói HTML trong Qt resource nhưng nạp vào WebView bằng `loadHtml()` vì QtWebView 5.12 không hỗ trợ tải trực tiếp `qrc:/` URL. Khi test, API key nên để Application restrictions = None và giới hạn theo API.

Để test trước, có thể để Application restrictions = None và chỉ giới hạn API ở `Maps JavaScript API` + `Places API`. Sau khi xác nhận hoạt động, nên chuyển sang một cơ chế restriction phù hợp với cách triển khai thực tế.


## 7. QtWebEngine/Chromium compatibility

`main.cpp` now sets the same Chromium flags that were proven to make the map render on the target Ubuntu machine:

```text
--disable-gpu --disable-gpu-compositing --no-sandbox
```

Therefore you should no longer need to start the application with a long `QTWEBENGINE_CHROMIUM_FLAGS=...` command. Just run the built executable.

For development only, `run_smartuidesign_safe.sh` is also included. The `--no-sandbox` flag is a compatibility workaround for this legacy Qt 5.12.2/Chromium environment; for a production deployment, upgrading Qt/QtWebEngine and re-enabling Chromium sandboxing should be considered.
