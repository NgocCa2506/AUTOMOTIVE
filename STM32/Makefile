# =============================================================================
#  Auto project - STM32F103C8 ECUs (register level, no HAL)        PHASE 5
#
#  make ECU=1                       Bootloader + App (TESTER=self) + OTA file + factory image
#  make ECU=1 flash                 ST-Link: factory image (Boot + App) @0x08000000
#  make ECU=1 TESTER=0 flash        same, App WITHOUT built-in tester (normal ECU on the bus)
#  make ECU=1 VERSION=1.2.0         App version written into the App Header
#  make ECU=1 flash-boot            ST-Link: bootloader only (no App -> LED 10 Hz)
#  make ECU=2 TARGET=1 flash-tester ST-Link: OTA tester image on board 2, updates ECU1 over CAN
#  make all-ecus                    build ECU 1, 2, 3 (TESTER=0) -> 3 OTA files for the Web/ESP32
#  make erase-dtc                   ST-Link: erase only the DTC area (2 KB @0x0800F800)
#  make test                        host tests (PC, no board)
#  make clean
#
#  Options: WDG=0 disable watchdog (debugging)
#  Windows: Arm GNU Toolchain + xPack Windows Build Tools + Python 3 + STM32CubeProgrammer in PATH
# =============================================================================
ECU            ?= 1
VERSION        ?= 1.0.0
TESTER         ?= self
WDG            ?= 1
TARGET         ?= 1
TARGET_VERSION ?= 1.0.1

PREFIX   ?= arm-none-eabi-
CC       := $(PREFIX)gcc
OBJCOPY  := $(PREFIX)objcopy
SIZE     := $(PREFIX)size
PYTHON   ?= python
PROG_CLI ?= STM32_Programmer_CLI

VER_WORDS := $(subst ., ,$(VERSION))
ifeq ($(TESTER),self)
  APP_TST  := -DTST_TARGET=$(ECU) -DCAN_LOOPBACK=1
else
  APP_TST  := -DTST_TARGET=0 -DCAN_LOOPBACK=0
endif

ROOT     := build/ecu$(ECU)
BOOT_DIR := $(ROOT)/boot
APP_DIR  := $(ROOT)/app_$(TESTER)_v$(VERSION)
TST_DIR  := $(ROOT)/tester_for_ecu$(TARGET)_v$(TARGET_VERSION)

INC      := -ICommon -IPlatform -IConfig -IMCAL -IECUAL -IServices -IBootloader -IApp -ITest_Target
CPUFLAGS := -mcpu=cortex-m3 -mthumb
CFLAGS   := $(CPUFLAGS) -std=c99 -Os -g3 -Wall -Wextra -Wshadow -Wno-unused-parameter \
            -ffreestanding -fno-common -ffunction-sections -fdata-sections \
            -DECU_ID=$(ECU) -DWDG_ENABLE=$(WDG) $(INC)
LDFLAGS  := $(CPUFLAGS) -nostdlib -nostartfiles -Wl,--gc-sections -Wl,--print-memory-usage

DEF_BOOT := -DBUILD_BOOT -DTST_TARGET=0 -DCAN_LOOPBACK=0
DEF_APP  := -DBUILD_APP $(APP_TST) \
            -DAPP_VER_MAJOR=$(word 1,$(VER_WORDS)) -DAPP_VER_MINOR=$(word 2,$(VER_WORDS)) -DAPP_VER_PATCH=$(word 3,$(VER_WORDS))
DEF_TST  := -DBUILD_TESTER -DTST_TARGET=$(TARGET) -DCAN_LOOPBACK=0

# ---------------------------------------------------------------- sources
SRC_MCAL := Common/Lib.c Startup/startup_stm32f103.c \
            MCAL/Mcu.c MCAL/Port.c MCAL/Dio.c MCAL/Gpt.c MCAL/Wdg.c MCAL/Can.c \
            ECUAL/CanIf.c Config/Port_Cfg.c Config/CanIf_Cfg.c
SRC_DIAG := $(SRC_MCAL) MCAL/Fls.c Config/Fls_Cfg.c \
            Services/CanTp.c Services/PduR.c Services/Dcm.c Services/Crc.c Services/BootIf.c

SRC_BOOT := $(SRC_DIAG) Config/Dcm_Cfg_Boot.c \
            Bootloader/Boot_Main.c Bootloader/Boot_Ctrl.c Bootloader/Boot_Dcm.c Bootloader/Boot_Info.c

SRC_APP  := $(SRC_DIAG) Config/Dcm_Cfg_App.c Config/Com_Cfg.c Config/Dem_Cfg.c Config/NvM_Cfg.c \
            Services/Com.c Services/Dcm_Dtc.c Services/Dcm_Mem.c Services/Dem.c Services/NvM.c Services/MemIf.c Services/Fee.c \
            ECUAL/IoHwAb.c \
            App/App_Main.c App/App_Dcm.c App/Rte.c App/Swc_Sensor.c
ifeq ($(ECU),2)
SRC_APP  += ECUAL/Cdd_Ina219.c ECUAL/Cdd_Ina219_I2c.c
else
SRC_APP  += MCAL/Spi.c ECUAL/Cdd_Bmp280.c
endif
ifeq ($(TESTER),self)
SRC_APP  += Test_Target/Tst_Uds.c Test_Target/Tst_Led.c Test_Target/Tst_Script.c \
            Test_Target/Tst_ComMon.c Test_Target/Tst_TimeSrv.c Test_Target/App_SelfTest.c
endif
SRC_TST  := $(SRC_MCAL) Test_Target/Tst_Uds.c Test_Target/Tst_Led.c Test_Target/Ota_Tester.c Test_Target/Tester_Main.c

OBJ_BOOT := $(addprefix $(BOOT_DIR)/,$(SRC_BOOT:.c=.o))
OBJ_APP  := $(addprefix $(APP_DIR)/,$(SRC_APP:.c=.o))
OBJ_TST  := $(addprefix $(TST_DIR)/,$(SRC_TST:.c=.o)) $(TST_DIR)/Tst_OtaImage.o

BOOT_BIN := $(BOOT_DIR)/boot_mcu$(ECU).bin
APP_BIN  := $(APP_DIR)/app_mcu$(ECU).bin
OTA_BIN  := $(APP_DIR)/ota_mcu$(ECU)_v$(VERSION).bin
FACTORY  := $(APP_DIR)/factory_mcu$(ECU).bin
TST_BIN  := $(TST_DIR)/tester_mcu$(ECU)_for_ecu$(TARGET).bin
TGT_OTA  := build/ecu$(TARGET)/app_0_v$(TARGET_VERSION)/ota_mcu$(TARGET)_v$(TARGET_VERSION).bin

.PHONY: all boot ota tester all-ecus flash flash-boot flash-tester erase-dtc test clean FORCE

all: $(FACTORY)
	@echo "==> ECU$(ECU) TESTER=$(TESTER) v$(VERSION): $(FACTORY)"

boot:   $(BOOT_BIN)
ota:    $(OTA_BIN)
tester: $(TST_BIN)
	@echo "==> OTA tester on ECU$(ECU) board, target ECU$(TARGET) v$(TARGET_VERSION): $(TST_BIN)"

all-ecus:
	$(MAKE) ECU=1 TESTER=0 VERSION=$(VERSION)
	$(MAKE) ECU=2 TESTER=0 VERSION=$(VERSION)
	$(MAKE) ECU=3 TESTER=0 VERSION=$(VERSION)

# ------------------------------------------------------------- compile
$(BOOT_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEF_BOOT) -c $< -o $@

$(APP_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEF_APP) -c $< -o $@

$(TST_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEF_TST) -c $< -o $@

$(TST_DIR)/Tst_OtaImage.o: $(TST_DIR)/Tst_OtaImage.c
	$(CC) $(CFLAGS) $(DEF_TST) -c $< -o $@

# ---------------------------------------------------------------- link
$(BOOT_DIR)/boot_mcu$(ECU).elf: $(OBJ_BOOT) Linker/boot.ld
	$(CC) $(LDFLAGS) -T Linker/boot.ld -Wl,-Map=$(BOOT_DIR)/boot.map $(OBJ_BOOT) -lgcc -o $@
	$(SIZE) $@

$(APP_DIR)/app_mcu$(ECU).elf: $(OBJ_APP) Linker/app.ld
	$(CC) $(LDFLAGS) -T Linker/app.ld -Wl,-Map=$(APP_DIR)/app.map $(OBJ_APP) -lgcc -o $@
	$(SIZE) $@

$(TST_DIR)/tester_mcu$(ECU)_for_ecu$(TARGET).elf: $(OBJ_TST) Linker/standalone.ld
	$(CC) $(LDFLAGS) -T Linker/standalone.ld -Wl,-Map=$(TST_DIR)/tester.map $(OBJ_TST) -lgcc -o $@
	$(SIZE) $@

%.bin: %.elf
	$(OBJCOPY) -O binary --gap-fill 0xFF $< $@

# ------------------------------------------------------- OTA / factory
$(OTA_BIN): $(APP_BIN) Tools/ota_pack.py
	$(PYTHON) Tools/ota_pack.py pack --bin $(APP_BIN) --ecu $(ECU) --version $(VERSION) --out $@

$(FACTORY): $(BOOT_BIN) $(OTA_BIN)
	$(PYTHON) Tools/ota_pack.py factory --boot $(BOOT_BIN) --ota $(OTA_BIN) --out $@

# ------------------------------------------------- tester embedded image
$(TGT_OTA): FORCE
	$(MAKE) ECU=$(TARGET) TESTER=0 VERSION=$(TARGET_VERSION) WDG=$(WDG) ota

$(TST_DIR)/Tst_OtaImage.c: $(TGT_OTA) Tools/bin2c.py
	@mkdir -p $(dir $@)
	$(PYTHON) Tools/bin2c.py $(TGT_OTA) $@

FORCE:

# ---------------------------------------------------------------- flash
# The factory image ends before the DTC area -> stored DTCs survive a re-flash.
flash: $(FACTORY)
	$(PROG_CLI) -c port=SWD mode=UR -w $(FACTORY) 0x08000000 -v -rst

flash-boot: $(BOOT_BIN)
	$(PROG_CLI) -c port=SWD mode=UR -e all -w $(BOOT_BIN) 0x08000000 -v -rst

flash-tester: $(TST_BIN)
	$(PROG_CLI) -c port=SWD mode=UR -e all -w $(TST_BIN) 0x08000000 -v -rst

erase-dtc:
	$(PROG_CLI) -c port=SWD mode=UR -e 62 63 -rst

test:
	$(MAKE) -C Test_Host

clean:
	rm -rf build
	$(MAKE) -C Test_Host clean
