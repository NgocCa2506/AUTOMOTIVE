/**
 * @file    Ecu_Cfg.h
 * @brief   Per-ECU compile-time configuration. Selected by ECU=1/2/3 (Makefile -> -DECU_ID).
 *          Pin map: 00_SYSTEM_CONTRACT.md section 2a. DTC list: 50_DTC_STORAGE_2KB.md.
 */
#ifndef ECU_CFG_H
#define ECU_CFG_H

#ifndef ECU_ID
#error "ECU_ID must be defined (1, 2 or 3)"
#endif
#if (ECU_ID < 1) || (ECU_ID > 3)
#error "ECU_ID out of range"
#endif

#if (ECU_ID == 1) || (ECU_ID == 3)
  #define ECU_NUM_BMP280   2u
  #define ECU_HAS_IR       1u
  #define ECU_HAS_INA219   0u
#else
  #define ECU_NUM_BMP280   0u
  #define ECU_HAS_IR       0u
  #define ECU_HAS_INA219   1u
#endif

/* Bootloader version (DID 0xF180) */
#define BOOT_SW_VERSION_MAJOR   1u
#define BOOT_SW_VERSION_MINOR   0u
#define BOOT_SW_VERSION_PATCH   0u

/* ---------------------------------------------- DTC thresholds (phase 5) */
#define APP_OVERTEMP_SET_C100    4000    /* > 40.00 C  -> over-temperature FAILED */
#define APP_OVERTEMP_CLR_C100    3800    /* < 38.00 C  -> PASSED                  */
#define APP_OVERCURRENT_SET_MA   500     /* |I| > 500 mA -> over-current FAILED   */
#define APP_OVERCURRENT_CLR_MA   450
#define APP_UNDERVOLT_ENABLE     1u      /* 0: no under-voltage DTC               */
#define APP_UNDERVOLT_SET_MV     9600    /* 3S Li-ion: bus < 9.6 V (3.2 V/cell) -> FAILED (phase 7) */
#define APP_UNDERVOLT_CLR_MV     9900    /* bus > 9.9 V (3.3 V/cell) -> PASSED                      */

/* Tire low pressure DTC (phase 8), per BMP280, fixed at build time (the IVI colours are separate) */
#define APP_LOWPRESS_SET_PA      95000u  /* < 95.0 kPa -> low tire pressure FAILED */
#define APP_LOWPRESS_CLR_PA      97000u  /* > 97.0 kPa -> PASSED                   */

/* Test hooks: 0 = no built-in tester (default for real builds) */
#ifndef TST_TARGET
#define TST_TARGET 0
#endif

#endif /* ECU_CFG_H */
