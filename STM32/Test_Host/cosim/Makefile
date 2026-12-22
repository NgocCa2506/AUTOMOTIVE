# [TEST ONLY] Co-simulation ESP32 gateway <-> STM32 firmware on the PC.
#   make -C Test_Host/cosim ESP32_DIR=<path to ESP32_Gateway>
# ESP32 sources are compiled with the ESP32 include paths only (both projects have
# Std_Types.h / CanIf.h / Com.h ...); EspBridge.h is the only shared header.
CC      := gcc
CXX     := g++
PYTHON  ?= python3
ESP32_DIR ?= ../../../ESP32
OUT     := out
ECUS    ?= 1 2 3
E       := $(ESP32_DIR)/lib
ESP_INC := -I. -I$(E)/Common/src -I$(E)/Config/src -I$(E)/Mcal/src -I$(E)/EcuAbstraction/src -I$(E)/Services/src \
           -I$(E)/Cdd/src -I$(E)/Rte/src -I$(E)/Swc/src -I$(E)/Infra/src
STM_INC := -I. -I.. -I../../Common -I../../Platform -I../../Config -I../../MCAL -I../../ECUAL -I../../Services \
           -I../../Bootloader -I../../App -I../../Test_Target -I$(E)/Cdd/src -I$(E)/Swc/src
CFLAGS  := -std=gnu99 -g -O1 -Wall -Wno-unused-parameter -DHOST_TEST $(STM_INC)
CXXSTM  := -std=c++11 -g -O1 -Wall -Wextra -Wno-unused-parameter -DHOST_TEST $(STM_INC)
CXXESP  := -std=c++11 -g -O1 -Wall -Wextra -Wno-unused-parameter $(ESP_INC)
ESP_SRC := $(E)/Cdd/src/DiagTester_Crc32.cpp $(E)/Cdd/src/DiagTester_Backup.cpp $(E)/Swc/src/Update_Logic.cpp $(E)/Cdd/src/DiagTester_IsoTp.cpp $(E)/Cdd/src/DiagTester_Uds.cpp \
           $(E)/Cdd/src/DiagTester_OtaImage.cpp $(E)/Cdd/src/DiagTester_OtaFlasher.cpp $(E)/Cdd/src/DiagTester_Services.cpp \
           $(E)/EcuAbstraction/src/CanIf.cpp $(E)/Config/src/CanIf_Cfg.cpp $(E)/Config/src/Com_Cfg.cpp \
           $(E)/Services/src/Com.cpp $(E)/Services/src/TimeSync.cpp $(E)/Rte/src/Rte.cpp $(E)/Swc/src/Swc_DiagManager.cpp $(E)/Swc/src/Swc_VehicleData.cpp \
           $(E)/Swc/src/VehicleData_Logic.cpp $(E)/Swc/src/Notification_Logic.cpp $(E)/Swc/src/Swc_Notification.cpp \
           esp_side.cpp
STACK   := ../../Common/Lib.c ../../ECUAL/CanIf.c ../../Services/CanTp.c ../../Services/PduR.c ../../Services/Dcm.c \
           ../../Services/Crc.c ../../Services/BootIf.c ../../Config/CanIf_Cfg.c ../../Config/Fls_Cfg.c \
           ../../Bootloader/Boot_Ctrl.c ../mock_mcal.c
BOOT_C  := $(STACK) ../../Config/Dcm_Cfg_Boot.c ../../Bootloader/Boot_Dcm.c
APP_C   := $(STACK) ../../Config/Dcm_Cfg_App.c ../../Config/Com_Cfg.c ../../Config/Dem_Cfg.c ../../Config/NvM_Cfg.c \
           ../../App/App_Dcm.c ../../Services/Com.c ../../Services/Dcm_Dtc.c ../../Services/Dcm_Mem.c ../../Services/Dem.c ../../Services/NvM.c \
           ../../Services/MemIf.c ../../Services/Fee.c ../../ECUAL/IoHwAb.c ../../App/Rte.c ../../App/Swc_Sensor.c

.PHONY: all clean
all:
	@mkdir -p $(OUT)/esp
	@for f in $(ESP_SRC); do $(CXX) $(CXXESP) -c $$f -o $(OUT)/esp/$$(basename $$f .cpp).o || exit 1; done
	@# global DATA of the ESP32 side (e.g. CanIf_RxPduCfg) has C names like the STM32 one -> prefix esp_
	@nm --defined-only $(OUT)/esp/*.o | awk '$$2 ~ /^[DRB]$$/ && $$3 !~ /^_Z/ {print $$3" esp_"$$3}' | sort -u > $(OUT)/esp/rename.txt
	@for o in $(OUT)/esp/*.o; do objcopy --redefine-syms=$(OUT)/esp/rename.txt $$o; done
	@fail=0; for e in $(ECUS); do \
	  o=$$(( e % 3 + 1 )); cdd="../../ECUAL/Cdd_Bmp280.c"; [ $$e = 2 ] && cdd="../../ECUAL/Cdd_Ina219.c"; \
	  rm -rf $(OUT)/o$$e && mkdir -p $(OUT)/o$$e; \
	  $(PYTHON) ../make_fake_app.py $(OUT)/a$$e.bin 20001 $$e; \
	  $(PYTHON) ../make_fake_app.py $(OUT)/b$$e.bin 23457 $$((e+10)); \
	  $(PYTHON) ../make_fake_app.py $(OUT)/c$$e.bin 20001 $$((e+20)); \
	  $(PYTHON) ../../Tools/ota_pack.py pack --bin $(OUT)/a$$e.bin --ecu $$e --version 1.2.3 --out $(OUT)/old$$e.bin > /dev/null; \
	  $(PYTHON) ../../Tools/ota_pack.py pack --bin $(OUT)/b$$e.bin --ecu $$e --version 2.0.0 --out $(OUT)/new$$e.bin > /dev/null; \
	  $(PYTHON) ../make_fake_app.py $(OUT)/d$$e.bin 21001 $$((e+30)); \
	  $(PYTHON) ../../Tools/ota_pack.py pack --bin $(OUT)/d$$e.bin --ecu $$e --version 2.0.1 --out $(OUT)/bad$$e.bin > /dev/null; \
	  $(PYTHON) ../../Tools/ota_pack.py pack --bin $(OUT)/c$$e.bin --ecu $$o --version 1.2.3 --out $(OUT)/wrong$$e.bin > /dev/null; \
	  for f in $(BOOT_C); do $(CC) $(CFLAGS) -DECU_ID=$$e -DBUILD_BOOT -DTST_TARGET=0 -c $$f -o $(OUT)/o$$e/boot_$$(basename $$f .c).o || exit 1; done; \
	  for f in $(APP_C) $$cdd; do $(CC) $(CFLAGS) -DECU_ID=$$e -DBUILD_APP -DTST_TARGET=0 -c $$f -o $(OUT)/o$$e/app_$$(basename $$f .c).o || exit 1; done; \
	  $(CXX) $(CXXSTM) -DECU_ID=$$e -DBUILD_BOOT -DTST_TARGET=0 cosim_update.cpp $(OUT)/esp/*.o $(OUT)/o$$e/boot_*.o -o $(OUT)/cosim_update$$e || exit 1; \
	  $(CXX) $(CXXSTM) -DECU_ID=$$e -DBUILD_BOOT -DTST_TARGET=0 cosim_boot.cpp $(OUT)/esp/*.o $(OUT)/o$$e/boot_*.o -o $(OUT)/cosim_boot$$e || exit 1; \
	  $(CXX) $(CXXSTM) -DECU_ID=$$e -DBUILD_APP -DTST_TARGET=0 cosim_app.cpp $(OUT)/esp/*.o $(OUT)/o$$e/app_*.o -o $(OUT)/cosim_app$$e || exit 1; \
	  ./$(OUT)/cosim_boot$$e $(OUT)/old$$e.bin $(OUT)/new$$e.bin $(OUT)/wrong$$e.bin > $(OUT)/boot$$e.log || fail=1; tail -1 $(OUT)/boot$$e.log; \
	  ./$(OUT)/cosim_update$$e $(OUT)/old$$e.bin $(OUT)/new$$e.bin $(OUT)/bad$$e.bin > $(OUT)/update$$e.log || fail=1; tail -1 $(OUT)/update$$e.log; \
	  ./$(OUT)/cosim_app$$e > $(OUT)/app$$e.log || fail=1; tail -1 $(OUT)/app$$e.log; \
	done; \
	if [ $$fail -ne 0 ]; then echo "*** COSIM FAILED (see Test_Host/cosim/$(OUT)/*.log)"; exit 1; else echo "*** ALL COSIM TESTS PASSED"; fi
clean:
	rm -rf $(OUT)
