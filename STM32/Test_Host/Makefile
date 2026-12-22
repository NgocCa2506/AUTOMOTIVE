# Host tests (gcc on PC, no board):  make -C Test_Host
# Copilot runs these before every delivery. On Windows needs a native gcc (MSYS2 / w64devkit).
CC     := gcc
PYTHON ?= python3
OUT    := out
ECUS   ?= 1 2 3
INC    := -I. -I../Common -I../Platform -I../Config -I../MCAL -I../ECUAL -I../Services -I../Bootloader -I../App -I../Test_Target
CFLAGS := -std=gnu99 -g -O1 -Wall -Wextra -Wno-unused-parameter -DHOST_TEST $(INC)
STACK  := ../Common/Lib.c ../ECUAL/CanIf.c ../Services/CanTp.c ../Services/PduR.c ../Services/Dcm.c \
          ../Services/Crc.c ../Services/BootIf.c ../Config/CanIf_Cfg.c ../Config/Fls_Cfg.c \
          ../Bootloader/Boot_Ctrl.c mock_mcal.c
APPSTK := $(STACK) ../Config/Dcm_Cfg_App.c ../Config/Com_Cfg.c ../Config/Dem_Cfg.c ../Config/NvM_Cfg.c \
          ../App/App_Dcm.c ../Services/Com.c ../Services/Dcm_Dtc.c ../Services/Dcm_Mem.c ../Services/Dem.c ../Services/NvM.c \
          ../Services/MemIf.c ../Services/Fee.c ../ECUAL/IoHwAb.c ../App/Rte.c ../App/Swc_Sensor.c \
          ../Test_Target/Tst_ComMon.c ../Test_Target/Tst_TimeSrv.c ../Test_Target/Tst_Uds.c
APP    := $(APPSTK) ../Test_Target/Tst_Script.c ../Test_Target/Tst_Led.c ../Test_Target/App_SelfTest.c test_app.c
SENS   := $(APPSTK) test_sensor.c
DEM    := $(APPSTK) test_dem.c
BOOT   := $(STACK) ../Test_Target/Tst_Uds.c ../Config/Dcm_Cfg_Boot.c ../Bootloader/Boot_Dcm.c ../Test_Target/Ota_Tester.c test_boot.c
CDD1   := ../MCAL/Dio.c ../ECUAL/Cdd_Bmp280.c
CDD2   := ../ECUAL/Cdd_Ina219.c

.PHONY: all clean
all:
	@mkdir -p $(OUT)
	@fail=0; for e in $(ECUS); do \
	  o=$$(( e % 3 + 1 )); cdd="../ECUAL/Cdd_Bmp280.c"; [ $$e = 2 ] && cdd="$(CDD2)"; \
	  $(PYTHON) make_fake_app.py $(OUT)/app$$e.bin 20001 $$e; \
	  $(PYTHON) make_fake_app.py $(OUT)/new$$e.bin 23457 $$((e+10)); \
	  $(PYTHON) make_fake_app.py $(OUT)/oth$$e.bin 20001 $$((e+20)); \
	  $(PYTHON) ../Tools/ota_pack.py pack --bin $(OUT)/app$$e.bin --ecu $$e --version 1.2.3 --out $(OUT)/fac$$e.bin > /dev/null; \
	  $(PYTHON) ../Tools/ota_pack.py pack --bin $(OUT)/new$$e.bin --ecu $$e --version 2.0.0 --out $(OUT)/new_ota$$e.bin > /dev/null; \
	  $(PYTHON) ../Tools/ota_pack.py pack --bin $(OUT)/oth$$e.bin --ecu $$o --version 1.2.3 --out $(OUT)/wrong$$e.bin > /dev/null; \
	  $(PYTHON) ../Tools/bin2c.py $(OUT)/new_ota$$e.bin $(OUT)/img$$e.c; \
	  T="-DECU_ID=$$e -DBUILD_APP -DTST_TARGET=$$e -DAPP_VER_MAJOR=1 -DAPP_VER_MINOR=2 -DAPP_VER_PATCH=3"; \
	  $(CC) $(CFLAGS) $$T $(APP)  $$cdd -o $(OUT)/test_app$$e    || exit 1; \
	  $(CC) $(CFLAGS) $$T $(SENS) $$cdd -o $(OUT)/test_sensor$$e || exit 1; \
	  $(CC) $(CFLAGS) $$T $(DEM)  $$cdd -o $(OUT)/test_dem$$e    || exit 1; \
	  $(CC) $(CFLAGS) -DECU_ID=$$e -DBUILD_BOOT -DTST_TARGET=$$e $(BOOT) $(OUT)/img$$e.c -o $(OUT)/test_boot$$e || exit 1; \
	  ./$(OUT)/test_sensor$$e > $(OUT)/sensor$$e.log || fail=1; tail -1 $(OUT)/sensor$$e.log; \
	  ./$(OUT)/test_dem$$e > $(OUT)/dem$$e.log || fail=1; tail -1 $(OUT)/dem$$e.log; \
	  ./$(OUT)/test_app$$e $(OUT)/fac$$e.bin > $(OUT)/app$$e.log || fail=1; tail -1 $(OUT)/app$$e.log; \
	  ./$(OUT)/test_boot$$e $(OUT)/fac$$e.bin $(OUT)/wrong$$e.bin > $(OUT)/boot$$e.log || fail=1; tail -1 $(OUT)/boot$$e.log; \
	done; \
	if [ $$fail -ne 0 ]; then echo "*** HOST TESTS FAILED (see Test_Host/$(OUT)/*.log)"; exit 1; else echo "*** ALL HOST TESTS PASSED"; fi

clean:
	rm -rf $(OUT)
