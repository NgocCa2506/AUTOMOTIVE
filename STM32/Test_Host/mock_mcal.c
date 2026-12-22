#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mock_mcal.h"
#include "Can.h"
#include "CanIf_Cbk.h"
#include "Dio.h"
#include "Fls.h"
#include "Fls_Cfg.h"
#include "Gpt.h"
#include "Flash_Layout.h"
#include "Tst_Led.h"
#include "Ecu_Cfg.h"
#if (ECU_NUM_BMP280 > 0u)
#include "Spi.h"
#endif
#if (ECU_HAS_INA219 == 1u)
#include "Cdd_Ina219_I2c.h"
#endif

uint8   sim_flash[SIM_FLASH_SIZE];
int     sim_writeBudget = -1;
uint32  sim_tick;
int     sim_resetPending;
int     sim_resetCount;
int     sim_randomBus;
uint32  sim_txFrames;
uint32  sim_eraseCount;
int     sim_busOff;
SimHookFn sim_hook;
uint16  sim_hookIds[2];
SimTapFn sim_tap;
int     sim_dropNextFromId;
int     sim_flashTiming;
int     sim_stminViolations;
static uint32 sim_usAcc;
static uint32 lastCfTick[3]; static int lastCfValid[3];
SimBmp  sim_bmp[2];
int     sim_spiCorruptedByI2cMode;
int     sim_irLevel = 1;
int     sim_inaPresent;
uint16  sim_inaReg[8];

/* ---------------- Mcu / Gpt / BKP */
Mcu_ResetType Mcu_GetResetReason(void) { return MCU_RESET_UNDEFINED; }
void Mcu_PerformReset(void) { sim_resetCount++; sim_resetPending = 1; }   /* harness re-inits the ECU */
uint32 Mcu_GetApb1Freq(void) { return 36000000u; }
uint32 Gpt_GetTickMs(void) { return sim_tick; }
void Gpt_DelayMs(uint32 ms) { sim_tick += ms; }
static uint16 sim_bkp;
uint16 Tst_Stage_Read(void) { return sim_bkp; }
void Tst_Stage_Write(uint16 v) { sim_bkp = v; }

/* ---------------- Dio (LED, CS lines, IR) */
static uint8 dio_out[48];
Dio_LevelType Dio_ReadChannel(Dio_ChannelType ch)
{
#if (ECU_HAS_IR == 1u)
    if (ch == DIO_CH_IR) return sim_irLevel ? STD_HIGH : STD_LOW;
#endif
    return dio_out[ch];
}
void Dio_WriteChannel(Dio_ChannelType ch, Dio_LevelType l)
{
#if (ECU_NUM_BMP280 > 0u)
    int i;
    static const Dio_ChannelType cs[2] = { DIO_CH_BMP1_CS, DIO_CH_BMP2_CS };
    for (i = 0; i < 2; i++) if (ch == cs[i] && l == STD_LOW && sim_bmp[i].present) sim_bmp[i].inSpiMode = 1;
#endif
    dio_out[ch] = l;
}
Dio_LevelType Dio_FlipChannel(Dio_ChannelType ch) { dio_out[ch] = (uint8)!dio_out[ch]; return dio_out[ch]; }

/* ---------------- Spi + BMP280 model */
static __attribute__((unused)) void put_adc(SimBmp *b)
{
    b->regs[0xF7] = (uint8)(b->adcP >> 12); b->regs[0xF8] = (uint8)(b->adcP >> 4); b->regs[0xF9] = (uint8)((b->adcP & 0xF) << 4);
    b->regs[0xFA] = (uint8)(b->adcT >> 12); b->regs[0xFB] = (uint8)(b->adcT >> 4); b->regs[0xFC] = (uint8)((b->adcT & 0xF) << 4);
}
void sim_bmp_setup(int idx, int present, uint8 chipId)
{
    static const uint16 cal[12] = { 27504, 26435, (uint16)-1000, 36477, (uint16)-10685, 3024, 2855, 140,
                                    (uint16)-7, 15500, (uint16)-14600, 6000 };
    SimBmp *b = &sim_bmp[idx];
    int i;
    memset(b, 0, sizeof *b);
    b->present = present; b->chipId = chipId;
    b->regs[0xD0] = chipId;
    for (i = 0; i < 12; i++) { b->regs[0x88 + 2 * i] = (uint8)cal[i]; b->regs[0x89 + 2 * i] = (uint8)(cal[i] >> 8); }
    b->adcT = 519888; b->adcP = 415148;               /* datasheet example: 25.08 C, 100653 Pa */
    b->regs[0xF7] = 0x80; b->regs[0xFA] = 0x80;       /* 0x80000 until measuring */
}
void sim_bmp_set_adc_t(int idx, uint32 adcT)
{
    sim_bmp[idx].adcT = adcT;
    if ((sim_bmp[idx].regs[0xF4] & 3) == 3) put_adc(&sim_bmp[idx]);
}
void sim_bmp_set_adc_p(int idx, uint32 adcP)
{
    sim_bmp[idx].adcP = adcP;
    if ((sim_bmp[idx].regs[0xF4] & 3) == 3) put_adc(&sim_bmp[idx]);
}
#if (ECU_NUM_BMP280 > 0u)
void Spi_Init(void) {}
Std_ReturnType Spi_Transfer(Dio_ChannelType cs, const uint8 *tx, uint8 *rx, uint16 len)
{
    int idx = (cs == DIO_CH_BMP1_CS) ? 0 : 1, o = 1 - idx;
    SimBmp *b = &sim_bmp[idx];
    uint16 i;
    if (sim_bmp[o].present && !sim_bmp[o].inSpiMode) sim_spiCorruptedByI2cMode = 1;
    Dio_WriteChannel(cs, STD_LOW);
    if (!b->present) { if (rx) memset(rx, 0xFF, len); Dio_WriteChannel(cs, STD_HIGH); return E_OK; }
    if (tx[0] & 0x80) {
        uint8 r = (uint8)(tx[0] | 0x80);
        if (rx) { rx[0] = 0xFF; for (i = 1; i < len; i++) rx[i] = b->regs[(uint8)(r + i - 1)]; }
    } else {
        for (i = 0; i + 1 < len; i += 2) {
            uint8 reg = (uint8)(tx[i] | 0x80), v = tx[i + 1];
            if (reg == 0xE0 && v == 0xB6) { b->regs[0xF4] = 0; b->regs[0xF5] = 0; b->regs[0xF7] = 0x80; b->regs[0xFA] = 0x80; }
            else { b->regs[reg] = v; if (reg == 0xF4 && (v & 3) == 3) put_adc(b); }
        }
        if (rx) memset(rx, 0xFF, len);
    }
    Dio_WriteChannel(cs, STD_HIGH);
    return E_OK;
}
#endif

/* ---------------- INA219 model on I2C */
void sim_ina_setup(int present)
{
    memset(sim_inaReg, 0, sizeof sim_inaReg);
    sim_inaPresent = present;
    sim_inaReg[0] = 0x399F;
    sim_inaReg[2] = (uint16)((11400 / 4) << 3) | 0x2;     /* 11400 mV (3S pack ~ 65 %), CNVR */
    sim_inaReg[4] = (uint16)1234;                          /* 123.4 mA      */
    sim_inaReg[3] = 310;                                    /* 620 mW        */
}
#if (ECU_HAS_INA219 == 1u)
void Cdd_Ina219_I2c_Init(void) {}
Std_ReturnType Cdd_Ina219_I2c_WriteReg16(uint8 addr7, uint8 reg, uint16 value)
{
    if (!sim_inaPresent || addr7 != 0x40 || reg > 5) return E_NOT_OK;
    if (reg == 0 && (value & 0x8000)) { sim_inaReg[0] = 0x399F; sim_inaReg[5] = 0; return E_OK; }
    sim_inaReg[reg] = value;
    return E_OK;
}
Std_ReturnType Cdd_Ina219_I2c_ReadReg16(uint8 addr7, uint8 reg, uint16 *value)
{
    if (!sim_inaPresent || addr7 != 0x40 || reg > 5) return E_NOT_OK;
    *value = sim_inaReg[reg];
    return E_OK;
}
#endif

/* ---------------- Can (bxCAN-like: 3 mailboxes in request order) + bus log */
typedef struct { uint16 id; uint8 dlc; uint8 d[8]; PduIdType pdu; int ext; } SimFrame;
static SimFrame mb[3]; static int mbCount;
static SimFrame ext[64]; static int extCount;
static PduIdType confQ[64]; static int confCount;
static SimFrame rxQ[64]; static int rxCount;
static uint16 filt[8]; static int filtCount;
static int logCnt[0x800]; static uint8 logLast[0x800][8];

Std_ReturnType Can_Init(const uint16 *rxIds, uint8 numIds)
{
    int i;
    if (numIds == 0u || numIds > CAN_MAX_RX_FILTER_IDS) return E_NOT_OK;
    for (i = 0; i < numIds; i++) filt[i] = rxIds[i];
    filtCount = numIds; mbCount = 0; confCount = 0; rxCount = 0; extCount = 0;
    return E_OK;
}
void Can_DeInit(void) {}
Can_ReturnType Can_Write(PduIdType pduId, uint16 canId, uint8 dlc, const uint8 *data)
{
    if (dlc > 8u) return CAN_NOT_OK;
    if (mbCount >= 3) return CAN_BUSY;
    mb[mbCount].id = canId; mb[mbCount].dlc = dlc; mb[mbCount].pdu = pduId; mb[mbCount].ext = 0;
    memcpy(mb[mbCount].d, data, 8);
    mbCount++;
    return CAN_OK;
}
void sim_bus_inject(uint16 id, const uint8 *d)
{
    if (id >= 0x7E0 && id <= 0x7E2) {                       /* STmin check of the tester */
        int k = id - 0x7E0;
        if ((d[0] >> 4) == 2) {
            if (lastCfValid[k] && (sim_tick - lastCfTick[k]) < 1u) sim_stminViolations++;
            lastCfTick[k] = sim_tick; lastCfValid[k] = 1;
        } else { lastCfValid[k] = 0; }
    }
    if (extCount < 64) { ext[extCount].id = id; ext[extCount].dlc = 8; memcpy(ext[extCount].d, d, 8); ext[extCount].ext = 1; extCount++; }
}
void sim_bus_inject_ecu(uint16 id, const uint8 *d)
{
    if (extCount < 64) { ext[extCount].id = id; ext[extCount].dlc = 8; memcpy(ext[extCount].d, d, 8); ext[extCount].ext = 2; extCount++; }
}
static void deliver(const SimFrame *f)
{
    int i;
    if (f->ext == 2) {                                       /* emulated ECU frame */
        logCnt[f->id & 0x7FF]++; memcpy(logLast[f->id & 0x7FF], f->d, 8);
        if (sim_dropNextFromId != 0 && f->id == (uint16)sim_dropNextFromId) { sim_dropNextFromId = 0; return; }
        if (sim_tap) sim_tap(f->id, f->d);
        return;
    }
    if (!f->ext && sim_dropNextFromId != 0 && f->id == (uint16)sim_dropNextFromId) { sim_dropNextFromId = 0; return; }
    if (!f->ext && sim_tap) sim_tap(f->id, f->d);
    logCnt[f->id & 0x7FF]++; memcpy(logLast[f->id & 0x7FF], f->d, 8);
    if (sim_hook && f->ext != 2 && (f->id == sim_hookIds[0] || f->id == sim_hookIds[1])) { sim_hook(f->id, f->d); return; }
    for (i = 0; i < filtCount; i++) if (filt[i] == f->id && rxCount < 64) { rxQ[rxCount++] = *f; break; }
}
int sim_bus_rx_count(uint16 id) { return logCnt[id & 0x7FF]; }
const uint8 *sim_bus_last(uint16 id) { return logLast[id & 0x7FF]; }
void sim_bus_clear_log(void) { memset(logCnt, 0, sizeof logCnt); }
void sim_bus_ms(void)
{
    int n = sim_randomBus ? (rand() % 4) : 3;
    while (extCount > 0 && n > 0) {
        SimFrame f = ext[0];
        memmove(&ext[0], &ext[1], sizeof(SimFrame) * (size_t)(extCount - 1)); extCount--;
        deliver(&f); n--;
    }
    while (n-- > 0 && mbCount > 0) {
        SimFrame f = mb[0];
        memmove(&mb[0], &mb[1], sizeof(SimFrame) * (size_t)(mbCount - 1)); mbCount--;
        sim_txFrames++;
        confQ[confCount++] = f.pdu;
        deliver(&f);
    }
}
void Can_MainFunction_Write(void)
{
    PduIdType q[64]; int n = confCount, i;
    memcpy(q, confQ, sizeof(PduIdType) * (size_t)n); confCount = 0;
    for (i = 0; i < n; i++) CanIf_TxConfirmation(q[i]);
}
void Can_MainFunction_Read(void)
{
    SimFrame q[64]; int n = rxCount, i;
    memcpy(q, rxQ, sizeof(SimFrame) * (size_t)n); rxCount = 0;
    for (i = 0; i < n; i++) CanIf_RxIndication(q[i].id, q[i].dlc, q[i].d);
}
boolean Can_IsBusOff(void) { return sim_busOff ? TRUE : FALSE; }
uint32 Can_GetRxOverrunCount(void) { return 0u; }

/* ---------------- Fls (same rules as MCAL/Fls.c, windows from Config/Fls_Cfg.c) */
boolean Fls_IsAllowed(uint32 addr, uint32 len)
{
    uint32 i;
    if ((len == 0u) || (addr < (BOOT_START_ADDR + BOOT_SIZE))) return FALSE;
    for (i = 0u; i < Fls_NumWindows; i++) {
        uint32 ws = Fls_Windows[i].start, we = ws + Fls_Windows[i].size;
        if ((addr >= ws) && (addr < we) && (len <= (we - addr))) return TRUE;
    }
    return FALSE;
}
void Fls_Init(void) {}
Std_ReturnType Fls_Erase(uint32 addr, uint32 len)
{
    if ((addr % FLASH_PAGE_SIZE) || (len % FLASH_PAGE_SIZE) || !Fls_IsAllowed(addr, len)) return E_NOT_OK;
    if (sim_writeBudget == 0) return E_NOT_OK;
    memset(&sim_flash[addr - SIM_FLASH_BASE], 0xFF, len);
    sim_eraseCount += len / FLASH_PAGE_SIZE;
    if (sim_flashTiming) sim_tick += 20u * (len / FLASH_PAGE_SIZE);   /* CPU stall during erase */
    return E_OK;
}
Std_ReturnType Fls_Write(uint32 addr, const uint8 *src, uint32 len)
{
    uint32 i;
    if ((addr & 1u) || !Fls_IsAllowed(addr, len + (len & 1u))) return E_NOT_OK;
    for (i = 0; i < len; i += 2) {
        uint8 *d = &sim_flash[addr + i - SIM_FLASH_BASE];
        uint16 cur = (uint16)(d[0] | (d[1] << 8));
        uint16 hw = (uint16)(src[i] | ((i + 1 < len ? src[i + 1] : 0xFF) << 8));
        if (cur == hw) continue;
        if (cur != 0xFFFF) return E_NOT_OK;
        if (sim_writeBudget == 0) return E_NOT_OK;
        if (sim_writeBudget > 0) sim_writeBudget--;
        d[0] = (uint8)hw; d[1] = (uint8)(hw >> 8);
        if (sim_flashTiming) { sim_usAcc += 60u; if (sim_usAcc >= 1000u) { sim_tick += sim_usAcc / 1000u; sim_usAcc %= 1000u; } }
    }
    return E_OK;
}
Std_ReturnType Fls_Read(uint32 addr, uint8 *dst, uint32 len)
{
    if (addr < SIM_FLASH_BASE || addr + len > SIM_FLASH_BASE + SIM_FLASH_SIZE) return E_NOT_OK;
    memcpy(dst, &sim_flash[addr - SIM_FLASH_BASE], len);
    return E_OK;
}
boolean Fls_IsBlank(uint32 addr, uint32 len)
{
    uint32 i;
    for (i = 0; i < len; i++) if (sim_flash[addr - SIM_FLASH_BASE + i] != 0xFF) return FALSE;
    return TRUE;
}

void sim_flash_erase_all(void) { memset(sim_flash, 0xFF, sizeof sim_flash); }
int sim_load(const char *path, uint32 addr)
{
    FILE *f = fopen(path, "rb"); long n;
    if (!f) { printf("cannot open %s\n", path); exit(2); }
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    if (fread(&sim_flash[addr - SIM_FLASH_BASE], 1, (size_t)n, f) != (size_t)n) exit(2);
    fclose(f);
    return (int)n;
}
