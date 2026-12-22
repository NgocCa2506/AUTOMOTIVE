/**
 * Host test of phase 4 (+ phase 5 Dem reports): CDD BMP280 / INA219 on simulated SPI / I2C
 * devices, IoHwAb IR debounce, Sensor SWC + RTE + Com frame layout, sensor DTCs.
 */
#include "sim_common.h"
#include "CanIf.h"
#include "Can.h"
#include "Com.h"
#include "NvM.h"
#include "Dem.h"
#include "Dem_Cfg.h"
#include "IoHwAb.h"
#include "Rte.h"
#include "Swc_Sensor.h"
#include "Lib.h"
#if (ECU_NUM_BMP280 > 0u)
#include "Cdd_Bmp280.h"
#endif
#if (ECU_HAS_INA219 == 1u)
#include "Cdd_Ina219.h"
#endif

int t_pass, t_fail;

static void run(int ms)
{
    while (ms-- > 0) {
        sim_tick++;
        sim_bus_ms();
        Can_MainFunction_Write();
        Can_MainFunction_Read();
        if (sim_tick % 10u == 0u) { IoHwAb_MainFunction(); Dem_MainFunction(); Com_MainFunctionTx(); }
        if (sim_tick % 100u == 0u) { Rte_MainFunction_100ms(); }
    }
}

static void boot_app(void)
{
    sim_tick = 1000; sim_bus_clear_log();
    NvM_Init(); Dem_Init();
    CanIf_Init(); Com_Init(); IoHwAb_Init();
#if (ECU_NUM_BMP280 > 0u)
    Cdd_Bmp280_Init();
#endif
#if (ECU_HAS_INA219 == 1u)
    Cdd_Ina219_Init();
#endif
    Rte_Start();
}

static __attribute__((unused)) int confirmed(Dem_EventIdType e)
{
    uint32 d; Dem_EventRecordType r;
    Dem_GetEventRecord(e, &d, &r);
    return (r.status & DEM_UDS_STATUS_CDTC) != 0;
}
static int failed(Dem_EventIdType e)
{
    uint32 d; Dem_EventRecordType r;
    Dem_GetEventRecord(e, &d, &r);
    return (r.status & DEM_UDS_STATUS_TF) != 0;
}

int main(void)
{
    const uint8 *f;
    uint16 data0 = CANID_COM_DATA0(ECU_ID), data1 = CANID_COM_DATA1(ECU_ID), stat = CANID_COM_STATUS(ECU_ID);
    printf("== SENSOR TEST (host) ECU%d ==\n", ECU_ID);
    sim_flash_erase_all(); sim_write_bootinfo();
    {   /* App Header with version 1.4.2 so the status frame can carry it */
        BootIf_AppHeaderType h; memset(&h, 0, sizeof h);
        h.magic = APPHDR_MAGIC; h.headerVersion = APPHDR_VERSION; h.ecuId = ECU_ID; h.swVersion = 0x00010402u;
        extern uint32 Crc_CalculateCRC32(const uint8 *, uint32, uint32, boolean);
        h.headerCrc32 = Crc_CalculateCRC32((const uint8 *)&h, 28, 0, TRUE);
        memcpy(&sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE], &h, sizeof h);
    }

#if (ECU_NUM_BMP280 > 0u)
    {
        sint32 t = 0; uint32 p = 0;
        printf("-- BMP280 driver\n");
        sim_bmp_setup(0, 1, 0x58); sim_bmp_setup(1, 1, 0x60);
        sim_spiCorruptedByI2cMode = 0;
        boot_app();
        CHECK(sim_spiCorruptedByI2cMode == 0, "init pulses BOTH CS first: no transfer while a device is still in I2C mode");
        CHECK(Cdd_Bmp280_IsReady(0) && Cdd_Bmp280_IsReady(1), "chip ID 0x58 (BMP280) and 0x60 (BME280) accepted");
        CHECK(sim_bmp[0].regs[0xF4] == 0x2F && sim_bmp[0].regs[0xF5] == 0x48, "ctrl_meas 0x2F (T x1, P x4, normal), config 0x48");
        CHECK(Cdd_Bmp280_Read(0, &t, &p) == E_OK && t == 2508 && p == 100653u,
              "datasheet example: adc_T 519888 -> 25.08 C, adc_P 415148 -> 100653 Pa");
        sim_bmp[1].present = 0;
        CHECK(Cdd_Bmp280_Read(1, &t, &p) == E_NOT_OK && !Cdd_Bmp280_IsReady(1), "wire unplugged -> read fails, device not ready");
        sim_bmp_setup(1, 1, 0x58); sim_bmp[1].inSpiMode = 1;
        CHECK(Cdd_Bmp280_InitDevice(1) == E_OK && Cdd_Bmp280_Read(1, &t, &p) == E_OK && t == 2508, "re-plugged -> re-init OK");
        sim_bmp_setup(1, 1, 0x55); sim_bmp[1].inSpiMode = 1;
        CHECK(Cdd_Bmp280_InitDevice(1) == E_NOT_OK, "wrong chip ID 0x55 -> rejected");
        sim_bmp_setup(1, 0, 0x58);
        CHECK(Cdd_Bmp280_InitDevice(1) == E_NOT_OK, "no device (MISO = 0xFF) -> rejected");
    }

    printf("-- IoHwAb IR debounce\n");
    {
        uint8 s = 9;
        sim_irLevel = 1; IoHwAb_Init();
        IoHwAb_GetIrState(&s); CHECK(s == 0, "PB7 HIGH -> no obstacle");
        sim_irLevel = 0; IoHwAb_MainFunction(); IoHwAb_MainFunction(); IoHwAb_GetIrState(&s);
        CHECK(s == 0, "LOW for 2 x 10 ms -> still 0 (debounce)");
        IoHwAb_MainFunction(); IoHwAb_GetIrState(&s);
        CHECK(s == 1, "LOW for 3 x 10 ms -> obstacle");
        sim_irLevel = 1; IoHwAb_MainFunction(); sim_irLevel = 0; IoHwAb_MainFunction(); IoHwAb_GetIrState(&s);
        CHECK(s == 1, "1 ms glitch ignored");
    }

    printf("-- SWC + RTE + Com frames\n");
    sim_flash_erase_all(); sim_write_bootinfo();
    {
        BootIf_AppHeaderType h; memset(&h, 0, sizeof h);
        h.magic = APPHDR_MAGIC; h.headerVersion = APPHDR_VERSION; h.ecuId = ECU_ID; h.swVersion = 0x00010402u;
        extern uint32 Crc_CalculateCRC32(const uint8 *, uint32, uint32, boolean);
        h.headerCrc32 = Crc_CalculateCRC32((const uint8 *)&h, 28, 0, TRUE);
        memcpy(&sim_flash[APP_HEADER_START_ADDR - SIM_FLASH_BASE], &h, sizeof h);
    }
    sim_bmp_setup(0, 1, 0x58); sim_bmp_setup(1, 1, 0x58); sim_irLevel = 0;
    boot_app();
    run(1000);
    f = sim_bus_last(data0);
    CHECK(sim_bus_rx_count(data0) >= 9 && sim_bus_rx_count(data0) <= 11, "DATA0 sent every 100 ms");
    CHECK(f[0] == 0x09 && f[1] == 0xCC && Lib_GetU32BE(&f[2]) == 100653u && f[6] == 1,
          "0x1n0: temp 0x09CC (25.08 C) | pressure 100653 Pa BE | valid 1");
    CHECK(sim_bus_rx_count(data1) >= 9 && sim_bus_last(data1)[6] == 1, "0x1n1: BMP280 #2 valid");
    f = sim_bus_last(stat);
    CHECK(f[0] == 1 && f[1] == 0 && f[2] == 0 && f[3] == 1 && f[4] == 4 && f[5] == 2 && f[6] == 0,
          "0x1nF: IR 1, DTC 0/0, version 1.4.2 from App Header, faults 0");
    {
        uint8 a1 = sim_bus_last(data0)[7];
        run(300);
        CHECK((uint8)(sim_bus_last(data0)[7] - a1) == 3, "alive counter +1 per 100 ms");
    }
    printf("-- sensor DTCs\n");
    sim_bmp[1].present = 0;
    run(200);
    CHECK(!failed(DEM_EVT_BMP2_COMM) && sim_bus_last(data1)[6] == 0, "BMP280 #2 unplugged 200 ms -> valid 0, no DTC yet (debounce)");
    run(200);
    CHECK(failed(DEM_EVT_BMP2_COMM) && sim_bus_last(stat)[6] == 0x02, "after 300 ms -> DTC 0x912013 failed, fault bit 1");
    run(100);
    CHECK(sim_bus_last(stat)[1] == 1 && sim_bus_last(stat)[2] == 1, "status frame: 1 confirmed DTC, DTC active");
    sim_bmp_setup(1, 1, 0x58); sim_bmp[1].inSpiMode = 1;
    run(1500);
    CHECK(sim_bus_last(data1)[6] == 1 && !failed(DEM_EVT_BMP2_COMM) && confirmed(DEM_EVT_BMP2_COMM) &&
          sim_bus_last(stat)[2] == 0, "re-plugged -> re-init within 1 s, DTC passed but stays confirmed");
    sim_bmp_set_adc_t(0, 575000);                       /* 42.32 C */
    run(500);
    CHECK(failed(DEM_EVT_OVERTEMP), "BMP280 #1 > 40 C -> over-temperature DTC 0x913098");
    sim_bmp_set_adc_t(0, 565000);                       /* ~39.2 C: hysteresis band */
    run(500);
    CHECK(failed(DEM_EVT_OVERTEMP), "39 C (between 38 and 40) -> still failed (hysteresis)");
    sim_bmp_set_adc_t(0, 519888);                       /* 25 C */
    run(500);
    CHECK(!failed(DEM_EVT_OVERTEMP) && confirmed(DEM_EVT_OVERTEMP), "25 C -> passed, stays confirmed");
    {
        uint8 out[7];
        Rte_DcmRead_0101(out);
        CHECK(Lib_GetU16BE(out) == 2508 && Lib_GetU32BE(&out[2]) == 100653u && out[6] == 1, "DID 0x0101 = same data as CAN");
    }
    printf("-- low tire pressure DTC (phase 8)\n");
    CHECK(Dem_GetNumberOfEvents() == 6, "MCU1/3: 6 Dem events");
    sim_bmp_set_adc_p(1, 440000);                       /* 96.4 kPa: between 95 and 97 from a good state */
    run(600);
    CHECK(!failed(DEM_EVT_LOWPRESS2), "96.4 kPa coming from 100.6 kPa -> no DTC (set threshold is 95.0)");
    sim_bmp_set_adc_p(1, 450000);                       /* 94.64 kPa */
    run(200);
    CHECK(!failed(DEM_EVT_LOWPRESS2) && (sim_bus_last(stat)[6] & 0x08) == 0, "94.6 kPa for 200 ms -> not yet (debounce)");
    run(300);
    CHECK(failed(DEM_EVT_LOWPRESS2) && !failed(DEM_EVT_LOWPRESS1), "94.6 kPa -> DTC 0x914216 on sensor #2 only");
    run(100);
    CHECK(sim_bus_last(stat)[6] == 0x08 && sim_bus_last(data1)[6] == 1, "status byte 6 = bit3 (low pressure #2), sensor still valid");
    sim_bmp_set_adc_p(1, 440000);                       /* 96.4 kPa: hysteresis */
    run(500);
    CHECK(failed(DEM_EVT_LOWPRESS2), "96.4 kPa (95..97) -> still failed");
    sim_bmp_set_adc_p(1, 430000);                       /* 98.1 kPa */
    run(500);
    CHECK(!failed(DEM_EVT_LOWPRESS2) && confirmed(DEM_EVT_LOWPRESS2) && (sim_bus_last(stat)[6] & 0x0C) == 0,
          "98.1 kPa -> passed, stays confirmed, bit cleared");
    sim_bmp_set_adc_p(0, 450000); run(500);
    CHECK(failed(DEM_EVT_LOWPRESS1) && (sim_bus_last(stat)[6] & 0x04), "sensor #1 low -> DTC 0x914116, bit2");
    sim_bmp[0].present = 0; run(500);
    CHECK(failed(DEM_EVT_LOWPRESS1) && failed(DEM_EVT_BMP1_COMM) && (sim_bus_last(stat)[6] & 0x05) == 0x05,
          "sensor #1 unplugged: no new low-pressure report (keeps state), comm DTC set");
    sim_bmp_setup(0, 1, 0x58); sim_bmp[0].inSpiMode = 1; run(1500);
    CHECK(!failed(DEM_EVT_LOWPRESS1) && !failed(DEM_EVT_BMP1_COMM), "re-plugged at 100.65 kPa -> both passed");
    sim_bmp_set_adc_p(1, 415148); run(200);
    sim_busOff = 1; run(400);
    CHECK(failed(DEM_EVT_CAN_BUSOFF), "CAN bus-off -> DTC 0xC07388");
    sim_busOff = 0; run(400);
    CHECK(!failed(DEM_EVT_CAN_BUSOFF), "bus-off recovered -> passed");
#endif

#if (ECU_HAS_INA219 == 1u)
    {
        Cdd_Ina219_DataType d;
        printf("-- INA219 driver\n");
        sim_ina_setup(1);
        boot_app();
        CHECK(Cdd_Ina219_IsReady() && sim_inaReg[5] == 4096 && sim_inaReg[0] == 0x399F, "init: config 0x399F, calibration 4096");
        CHECK(Cdd_Ina219_Read(&d) == E_OK && d.busMv == 11400 && d.currentMa == 123 && d.powerMw == 620,
              "11400 mV, 123 mA (raw 1234 x 0.1), 620 mW (raw 310 x 2)");
        sim_inaReg[4] = (uint16)(-500);
        CHECK(Cdd_Ina219_Read(&d) == E_OK && d.currentMa == -50, "negative current -50 mA");
        sim_inaReg[5] = 0;
        CHECK(Cdd_Ina219_Read(&d) == E_NOT_OK && !Cdd_Ina219_IsReady(), "INA219 brown-out (calibration lost) -> not ready");
        sim_inaPresent = 0;
        CHECK(Cdd_Ina219_InitDevice() == E_NOT_OK, "no device (NACK) -> init fails");
    }
    printf("-- SWC + RTE + Com frames\n");
    sim_ina_setup(1);
    boot_app();
    run(1000);
    f = sim_bus_last(data0);
    CHECK(sim_bus_rx_count(data0) >= 9, "0x120 sent every 100 ms");
    CHECK(Lib_GetU16BE(&f[0]) == 11400 && Lib_GetU16BE(&f[2]) == 123 && Lib_GetU16BE(&f[4]) == 620 && f[6] == 1,
          "0x120: 11400 mV | 123 mA | 620 mW | valid 1");
    CHECK(sim_bus_rx_count(data1) == 0, "0x121 never sent on MCU2");
    f = sim_bus_last(stat);
    CHECK(f[0] == 0xFF && f[1] == 0 && f[3] == 1 && f[4] == 4 && f[5] == 2 && f[6] == 0,
          "0x12F: IR 0xFF (no IR), no DTC, version 1.4.2, faults 0");
    printf("-- sensor DTCs\n");
    sim_inaPresent = 0; run(400);
    CHECK(sim_bus_last(data0)[6] == 0 && sim_bus_last(stat)[6] == 0x01 && failed(DEM_EVT_INA_COMM),
          "INA219 unplugged -> valid 0, fault bit 0, DTC 0x921013");
    sim_ina_setup(1); run(1500);
    CHECK(sim_bus_last(data0)[6] == 1 && !failed(DEM_EVT_INA_COMM), "re-plugged -> re-init within 1 s, DTC passed");
    sim_inaReg[4] = 6000; run(400);                     /* 600 mA */
    CHECK(failed(DEM_EVT_OVERCURRENT), "600 mA -> over-current DTC 0x922019");
    sim_inaReg[4] = (uint16)(-6000); run(400);
    CHECK(failed(DEM_EVT_OVERCURRENT), "-600 mA (reverse) -> still over-current");
    sim_inaReg[4] = 4700; run(400);
    CHECK(failed(DEM_EVT_OVERCURRENT), "470 mA (hysteresis 450..500) -> still failed");
    sim_inaReg[4] = 1000; run(400);
    CHECK(!failed(DEM_EVT_OVERCURRENT), "100 mA -> passed");
    sim_inaReg[2] = (uint16)((9000 / 4) << 3); run(400);
    CHECK(failed(DEM_EVT_UNDERVOLTAGE), "9.0 V (3S, 3.0 V/cell) -> under-voltage DTC 0x923016");
    sim_inaReg[2] = (uint16)((9800 / 4) << 3); run(400);
    CHECK(failed(DEM_EVT_UNDERVOLTAGE), "9.8 V (hysteresis 9.6..9.9) -> still failed");
    sim_inaReg[2] = (uint16)((11400 / 4) << 3); run(400);
    CHECK(!failed(DEM_EVT_UNDERVOLTAGE), "11.4 V -> passed");
    {
        uint8 out[7];
        Rte_DcmRead_0201(out);
        CHECK(Lib_GetU16BE(out) == 11400 && out[6] == 1, "DID 0x0201 = same data as CAN");
    }
#endif
    printf("SENSOR ECU%d: %d passed, %d failed\n", ECU_ID, t_pass, t_fail);
    return t_fail ? 1 : 0;
}
