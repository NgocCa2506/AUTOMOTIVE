# ESP32 Gateway – API cho Web dashboard và Qt IVI

Cùng dữ liệu trên 2 đường: **HTTP** (`http://esp32firmware.local` hoặc IP) và **USB-Serial 115200**
(App_Qt, `src/esp32controller.cpp`). Code: `lib/Swc/src/Swc_IviGateway_*.cpp` (chỉ đọc qua RTE).

## 1. HTTP

| Method | URL | Trả về |
|---|---|---|
| GET | `/api/ecus` | `ecus[]: {ecu, online, version, dtcConfirmed, dtcActive, sensorFaults, alive}`, `system: {ecuPower, powerOffPending, vehicleState, timeSynced, unixTime, canOk, canRx, canTxErrors, timeAnswers}` |
| GET | `/api/vehicle` | **[phase 7]** giống `{"type":"vehicle"}` của Serial (pin %, lốp, gương) |
| GET | `/api/updates` | **[phase 9]** giống `{"type":"updates"}` + `powerSeq` |
| GET | `/api/notifications` | **[phase 8]** giống `{"type":"notifications"}` |
| GET | `/api/settings` | **[phase 7]** khối setting của app Qt lưu trong NVS (`null` nếu chưa có) |
| GET | `/api/sensors` | `{"1":{online, bmp280:[{valid,tempC,pressPa}×2], ir}, "2":{online, ina219:{valid,busMv,currentMa,powerMw}}, "3":{…}}` |
| GET | `/api/ecu/info?ecu=N` | `info: {ok, mode: app/bootloader, appVersion, bootVersion}` (UDS 22) |
| GET | `/api/dtc?ecu=N` | `dtcs[]: {dtc:"912013", text:"B1120-13", status, testFailed, confirmed, occurrence, firstTime, lastTime, freezeFrame}` (UDS 19) |
| POST | `/api/dtc/clear` `{"ecu":N}` | UDS 14 FFFFFF |
| GET/POST | `/api/power` `{"on":true}` | relay ECU (OFF trong OTA → hoãn) |
| POST | `/api/vehicle-state` `{"state":"RUNNING"}` | RUNNING chặn OTA |
| POST | `/api/stm32/update` `{"file":"/firmware_vmcu1-1.0.1.bin","ecu":1}` | 202 / 400 / 403 (xe RUNNING, ECU tắt) / 409 (đang OTA) |
| GET | `/api/stm32/status` | `stage, message, file, ecu, version, nrc, sent, total, crc32, percent, busy, success` |
| | `/api/download`, `/api/files/*` | như cũ (Supabase → SPIFFS, quản lý file) |

- `online` = nhận frame 0x1nF trong 500 ms (ECU ở bootloader → offline).
- `firstTime/lastTime`: Unix UTC, `null` = ECU không có giờ lúc lỗi. IVI tự map `dtc` → mô tả.
- Đọc UDS trong lúc OTA → 409. ECU không trả lời → 504.

## 2. USB-Serial (Qt) – protocol v2 (phase 7)

CP2102, 115200 8N1, **mỗi dòng 1 JSON**. Log debug là text thường → Qt bỏ qua. Mỗi dòng JSON gửi bằng 1 lần
`Serial.write()` nên log của task khác không chen vào giữa. Link chạy ngay sau boot (Wi-Fi không chặn).

### 2.1 ESP32 → Qt

| Dòng | Khi nào | Nội dung |
|---|---|---|
| `{"type":"hello","proto":2}` | 1 lần sau boot | Qt gửi lại `sync` |
| `{"type":"state","lock","light","warn","ip"}` | trả `sync`, sau mỗi `setLock/Light/Warning`, khi IP đổi | giữ key v1 (app cũ vẫn đọc được) |
| `{"type":"settings","data":{…}\|null}` | trả `sync` | khối setting trong NVS; `null` = chưa có → Qt gửi `setSettings` |
| `{"type":"vehicle",…}` | mỗi **250 ms** + trả `sync` | xem 2.3 |
| `{"type":"ecus",…}`, `{"type":"sensors",…}` | mỗi 1 s | như HTTP `/api/ecus`, `/api/sensors` |
| `{"type":"ota","ota":{…}}` | mỗi 0.5 s khi OTA | như `/api/stm32/status` |
| `{"type":"dtc"}`, `{"type":"info"}`, `{"type":"result","cmd","success","message"}` | trả lệnh | `clearDtc` thêm `"ecu"` |
| `{"type":"notifications","unread":n,"items":[…]}` | trả `sync`, mỗi khi danh sách đổi | **phase 8**, xem 2.4 |

### 2.2 Qt → ESP32

| Lệnh | Ghi chú |
|---|---|
| `{"cmd":"sync"}` | Qt gửi khi mở cổng và lặp mỗi 2 s tới khi có trả lời |
| `{"cmd":"setLock\|setLight\|setWarning","value":b}` | lưu NVS, trả `state` |
| `{"cmd":"setSettings","data":{…}}` | **cả khối** setting (≤ 2048 byte JSON). Có hiệu lực ngay trong RAM, ghi NVS sau 1 s không đổi. Trả `result` |
| `readDtc`, `clearDtc`, `getInfo` (`"ecu":1..3`), `setPower`, `setVehicleState`, `startOta` | như phase 6; `clearDtc` thành công → xóa thông báo DTC của ECU đó |
| `{"cmd":"setTime","unix":n}` | **phase 8** – Qt gửi khi kết nối và mỗi 60 s; ESP32 dùng khi chưa có NTP |
| `{"cmd":"notifRead","id":n}`, `{"cmd":"notifReadAll"}`, `{"cmd":"notifDelete","id":n}` | **phase 8**, trả lại `notifications` |

### 2.3 `{"type":"vehicle"}`

```json
{"type":"vehicle",
 "battery":{"valid":true,"percent":40,"mv":11400,"ma":123,"charging":false},
 "tires":[{"pos":"FL","ecu":1,"idx":0,"online":true,"valid":true,"fault":false,"kPa":100.653,"tempC":25.08},
          {"pos":"FR",…},{"pos":"RL","ecu":3,"idx":0,…},{"pos":"RR",…}],
 "mirrors":{"left":true,"right":false},
 "vehicleState":"STOPPED","ecuPower":true}
```

| Trường | Nguồn / quy tắc (`Swc_VehicleData`, `lib/Config/src/Gw_Cfg.h`) |
|---|---|
| `battery.percent` | INA219 (ECU2), 3S Li-ion, đường cong xả 3.00 V/cell = 0 %, 3.73 = 20 %, 3.84 = 50 %, 4.11 = 90 %, 4.20 = 100 %; điện áp lọc EMA 1/4 mỗi 100 ms |
| `battery.charging` | dòng ≤ **−50 mA** liên tục **10 s** → true; > −50 mA **3 s** → false. INA219 nối: VIN+ = cực + pin, VIN− = điểm chung tải + sạc |
| `battery.valid` | ECU2 online và INA219 hợp lệ |
| `tires[].lowDtc` | **phase 8**: DTC áp suất thấp đang lỗi (bit 2/3 status) |
| `tires[]` | FL = ECU1 #1, FR = ECU1 #2, RL = ECU3 #1, RR = ECU3 #2 (`GW_TIRE_*`). `fault` = bit lỗi cảm biến trong frame status (phase 8 thêm DTC áp suất thấp) |
| `mirrors` | left = IR ECU1, right = IR ECU3 (`GW_MIRROR_*`), chỉ khi ECU online |

Màu / ngưỡng do Qt quyết định (`APP_QT/docs/VEHICLE_DATA.md`).

### 2.4 `{"type":"notifications"}` (phase 8)

```json
{"type":"notifications","unread":2,"items":[
  {"id":7,"kind":"dtc","ecu":1,"read":false,"active":true,"time":1767225600,
   "dtc":"914216","text":"B1142-16","status":47,"occurrence":2,"firstTime":1767220000,"lastTime":1767225600,
   "pos":"FR","freezeFrame":"09CC000171F009C40001869F"},
  {"id":6,"kind":"battery","ecu":0,"read":true,"active":false,"time":1767224000,"percent":18},
  {"id":5,"kind":"ota","ecu":2,"read":true,"active":false,"time":null,"success":true,"version":"1.0.1","message":"Update complete"},
  {"id":4,"kind":"ecu","ecu":3,"read":true,"active":false,"time":1767223000}]}
```

| Quy tắc (`lib/Swc/src/Swc_Notification.cpp`, `Notification_Logic.cpp`) | |
|---|---|
| Số lượng | tối đa **10**, mới nhất trước; đầy → bỏ cái cũ nhất **đã đọc và đã hết**, rồi cũ nhất đã đọc, rồi cũ nhất đã hết, cuối cùng cũ nhất |
| DTC | 1 item / (ECU, DTC); đọc lại khi frame status của ECU đổi (500 ms sau) hoặc mỗi 30 s khi có DTC đang lỗi. Lần lỗi mới (số lần tăng / lỗi lại) → lên đầu, chưa đọc. ECU không còn DTC đó (đã xóa) → item bị bỏ |
| `time` | DTC: `lastTime` của ECU (null → giờ gateway); khác: giờ gateway. `null` = chưa có giờ |
| Pin yếu | < 20 % liên tục 5 s và không sạc → 1 item; ≥ 25 % hoặc đang sạc → `active:false` |
| MCU mất kết nối | không có frame status > 0.5 + 1.5 s, khi relay đang bật, không tắt nguồn chờ, không OTA ECU đó |
| OTA | mỗi lần OTA xong → 1 item mới (`success`, `version`, `message`) |
| Lưu | NVS "ivi"/"notif" (blob ~0.9 KB), ghi sau 1 s không đổi |

### 2.5 Cập nhật + menu ổ khóa (phase 9)

ESP32 → Qt (khi đổi; 0.3 s một lần trong lúc chạy chuỗi, 2 s lúc rảnh):
```json
{"type":"updates","anyReady":true,"lowBattery":false,"busy":false,
 "ecus":[{"ecu":1,"offered":true,"version":"2.0.0","running":"1.4.2","decision":"accepted","download":"ready",
          "backup":true,"backupVersion":"1.4.2","message":""}, {...ecu 2}, {...ecu 3}]}
{"type":"powerSeq","busy":true,"action":"updateOff","state":"running","ecu":1,"step":"writing","percent":42,
 "message":"Đang nạp firmware","results":[{"ecu":1,"result":"none","version":null},...]}
```
`decision`: pending accepted rejected · `download`: none downloading ready error ·
`state`: idle running done restarting · `step`: prepare start checking enter_boot erasing writing verifying rebooting trial retrying restoring restart power_off ·
`result`: none updated kept restored service noBackup notReady.

Qt → ESP32:
| Lệnh | Ghi chú |
|---|---|
| `{"cmd":"updateDecision","ecu":1,"accept":true}` | Chấp nhận (tải) / Từ chối (xóa file). App đã hỏi "Có / Không" |
| `{"cmd":"updateRetry","ecu":1}` | tải lại khi `download = error` |
| `{"cmd":"powerAction","action":"start\|off\|updateOff\|updateRestart"}` | trả `result`; từ chối: "Pin yếu – không thể cập nhật", "Không có bản cập nhật sẵn sàng", "Đang cập nhật, vui lòng chờ" |

Thông báo (§2.4) thêm: `kind:"update"` (`version`, `running`, `decision`, `download`, `message`), `kind:"ota"` có `result`.
