## CHANGELOG phase 5 (2026-12-03)

| File | Thay đổi |
|---|---|
| Services/Fee.*, MemIf.*, NvM.*, Config/NvM_Cfg.* | Mới: lưu trữ DTC 2 page |
| Services/Dem.*, Config/Dem_Cfg.* | Mới: debounce, status UDS, record, time request |
| Services/Dcm_Dtc.* | Mới: 0x19 (01/02/04/06), 0x14 |
| Services/Com.*, Config/Com_Cfg.* | + I-PDU sự kiện TIME_REQ, RX TIME_SYNC 0x6F0 |
| Config/CanIf_Cfg.* | + 0x6F0 RX, 0x6F0+n TX; self-test thêm time server |
| Config/Ecu_Cfg.h | + ngưỡng DTC |
| App/Rte.*, App/Swc_Sensor.c | + báo Dem, freeze frame, bus-off monitor, status byte 1/2 |
| App/App_Main.c | + NvM_Init, Dem_Init, Dem_MainFunction, LED 4 Hz |
| Config/Dcm_Cfg_App.c | + 0x14, 0x19 |
| Common/Lib.h | + U24 BE |
| Test_Target/ | + Tst_TimeSrv; App_SelfTest bước 23–32 (MCU2: 21–30); resume sau reset tổng quát |
| Test_Host/ | + test_dem.c; test_sensor + DTC cảm biến; mock bus-off |
| Makefile | + Dem/NvM/MemIf/Fee/Dcm_Dtc, `erase-dtc` |
| docs/50, PROGRESS | Cập nhật |
