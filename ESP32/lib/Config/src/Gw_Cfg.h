/**
 * @file    Gw_Cfg.h
 * @brief   ECU (gateway) configuration: pins, network, timing.
 *          Secrets (Wi-Fi password, Supabase key) are in Gw_Secrets.h (not committed).
 */
#ifndef GW_CFG_H
#define GW_CFG_H

#include <stdint.h>

/* ---------------------------------------------------------------- CAN (Can / CanIf) */
#define GW_CAN_TX_PIN            4      /* -> CTX of the SN65HVD230 module */
#define GW_CAN_RX_PIN            5      /* <- CRX of the SN65HVD230 module */
#define GW_CAN_BITRATE_KBPS      500u

/* ---------------------------------------------------------------- ECU power (Dio / IoHwAb) */
#define GW_RELAY_PIN             26      /* relay supplying the 3 STM32 ECUs */
#define GW_RELAY_ACTIVE_HIGH     1       /* 0 for "low level trigger" relay modules */
#define GW_ECU_POWER_AT_BOOT     1       /* relay ON when the gateway starts */

/* ---------------------------------------------------------------- status LED (Dio) */
#define GW_LED_PIN               2       /* on-board LED: blinks 500 ms without Wi-Fi, 2 s when connected */
#define GW_LED_ACTIVE_HIGH       1

/* ---------------------------------------------------------------- vehicle network */
#define GW_NUM_ECUS              3u
#define GW_ECU_ONLINE_TIMEOUT_MS 500u    /* status frame 0x1nF missing -> ECU offline */

/* ---------------------------------------------------------------- time (StbM) */
#define GW_NTP_SERVER_1          "pool.ntp.org"
#define GW_NTP_SERVER_2          "time.google.com"

/* ---------------------------------------------------------------- connectivity (Infra) */
#define GW_MDNS_HOSTNAME         "esp32firmware"
#define GW_HTTP_PORT             80
#define GW_WIFI_TIMEOUT_MS       0u      /* phase 7: non-blocking, Wi-Fi connects in the background */
/* GW_SUPABASE_POLL_MS removed in phase 9: see GW_UPD_CATALOG_MS */
#define GW_IVI_SERIAL_BAUD       115200u

/* ---------------------------------------------------------------- vehicle data (Swc_VehicleData, phase 7) */
/* Battery: 3S Li-ion measured by the INA219 of ECU2. INA219 wiring: VIN+ = battery +,
 * VIN- = node of load AND charger -> discharge current > 0, charge current < 0.        */
#define GW_BATT_CELLS              3u
#define GW_BATT_CHARGE_MA          (-50)    /* current <= -50 mA = flowing INTO the battery  */
#define GW_BATT_CHARGE_CONFIRM_MS  10000u   /* ... for 10 s -> "charging"                    */
#define GW_BATT_CHARGE_RELEASE_MS  3000u    /* current > -50 mA for 3 s -> not charging      */
#define GW_BATT_SAMPLE_MS          100u     /* battery filter step                           */

/* Tires: which BMP280 (ECU, index 0/1) is which wheel. Change here if wired differently. */
#define GW_TIRE_FL_ECU   1u
#define GW_TIRE_FL_IDX   0u
#define GW_TIRE_FR_ECU   1u
#define GW_TIRE_FR_IDX   1u
#define GW_TIRE_RL_ECU   3u
#define GW_TIRE_RL_IDX   0u
#define GW_TIRE_RR_ECU   3u
#define GW_TIRE_RR_IDX   1u

/* Mirrors: LM393 IR of ECU1 = left mirror, of ECU3 = right mirror */
#define GW_MIRROR_LEFT_ECU   1u
#define GW_MIRROR_RIGHT_ECU  3u

/* ---------------------------------------------------------------- IVI (Swc_IviGateway, phase 7) */
#define GW_SETTINGS_MAX_LEN        2048u    /* JSON settings blob of the Qt app (NVS string)  */
#define GW_SETTINGS_SAVE_DELAY_MS  1000u    /* debounce NVS writes (slider drags)             */
#define GW_IVI_VEHICLE_PERIOD_MS   250u     /* {"type":"vehicle"} push period                 */
#define GW_IVI_ECUS_PERIOD_MS      1000u    /* {"type":"ecus"} / {"type":"sensors"} period    */
#define GW_IVI_RX_LINE_MAX         2300u    /* longest accepted line from the Qt app          */

/* ---------------------------------------------------------------- notifications (Swc_Notification, phase 8) */
#define GW_NOTIF_DTC_READ_DELAY_MS   500u     /* status frame changed -> read the DTCs after this delay */
#define GW_NOTIF_DTC_RETRY_MS        2000u    /* diag channel busy / no answer -> retry                 */
#define GW_NOTIF_DTC_REFRESH_MS      30000u   /* ECU with an active DTC: re-read periodically           */
#define GW_NOTIF_ECU_LOST_MS         1500u    /* offline this long (after the 500 ms timeout) = lost    */
#define GW_NOTIF_BATT_LOW_PERCENT    20u      /* < 20 % ...                                             */
#define GW_NOTIF_BATT_LOW_CONFIRM_MS 5000u    /* ... for 5 s -> "Pin yếu"                               */
#define GW_NOTIF_BATT_OK_PERCENT     25u      /* >= 25 % or charging -> episode over                    */
#define GW_NOTIF_SAVE_DELAY_MS       1000u    /* NVS write debounce                                     */

/* ---------------------------------------------------------------- time (StbM, phase 8) */
#define GW_IVI_TIME_RESEND_MS        60000u   /* Qt sends its clock on connect and every 60 s */

/* ---------------------------------------------------------------- updates (Swc_UpdateManager, phase 9) */
#define GW_UPD_MIN_BATTERY         30u      /* % : below -> "Pin yếu – không thể cập nhật"           */
#define GW_UPD_TRIAL_MS            10000u   /* new firmware must run this long before it is kept    */
#define GW_UPD_RETRIES             2u       /* retries after the first failed transfer               */
#define GW_UPD_CATALOG_MS          30000u   /* Supabase table read period                           */
#define GW_UPD_BACKUP_RETRY_MS     60000u   /* failed backup -> next try                             */
#define GW_UPD_POWER_OFF_MS        300u     /* relay off time of a power-cycle (bootloader window)   */
#define GW_UPD_PROBE_DELAY_MS      2000u    /* after power-on: ECUs silent this long -> probe UDS    */

#endif /* GW_CFG_H */
