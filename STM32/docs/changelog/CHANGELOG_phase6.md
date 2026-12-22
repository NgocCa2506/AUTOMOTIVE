## CHANGELOG phase 6 (2026-12-06)

### ESP32 (`Final` → `ESP32_Gateway`)
- Chia lớp AUTOSAR: `lib/{Common,Config,Mcal,EcuAbstraction,Services,Cdd,Rte,Swc,Infra}`; `src/main.cpp` chỉ gọi EcuM.
- Mới: Can(TWAI), Dio, Port, Gpt, CanIf, IoHwAb, Com, StbM, TimeSync, EcuM, Rte, SchM, Cdd_DiagTester (ISO-TP/UDS/OTA/DTC),
  Swc_OtaManager / DiagManager / PowerManager / IviGateway (HTTP + Qt Serial + JSON).
- Bỏ: STM32_OTA cũ (CanOtaTransport, OtaRte, Stm32Reset, ID 0x321/0x322, NRST), APIServer (→ WebHost + Swc_IviGateway), thư mục AUTOSAR/ README rỗng.
- Infra giữ logic cũ: WiFiManager (+timeout), SPIFFSManager, FileManager (+in-use callback), FirmwareDownloader, SupabasePoller.
- Web tách ra `web/` (admin.html thêm chọn ECU, stage mới, version/NRC). Docs vào `docs/`.
- Secrets → `lib/Config/src/Gw_Secrets.h` (gitignore).

### STM32 (`Auto_STM32`) – firmware không đổi
- Test_Host/mock_mcal: tap frame, ECU giả lập, drop frame, thời gian xóa/ghi Flash, kiểm tra STmin.
- Test_Host/cosim: code ESP32 thật (CanIf, Com, TimeSync, Rte, Swc_DiagManager, CDD) ↔ STM32 thật.
- docs/60, 70, PROGRESS.
