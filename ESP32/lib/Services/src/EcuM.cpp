/**
 * @file    EcuM.cpp
 *
 *  Tasks (FreeRTOS):
 *    "bsw"     core 1, prio 5 : Can_MainFunction_Read (10 ms wait) -> CanIf -> Com / Cdd / TimeSync,
 *                               Can_MainFunction_BusOff every 200 ms
 *    "swc-ota" core 1, prio 2 : created by Swc_OtaManager during a manual update (web dashboard)
 *    "swc-upd" core 1, prio 2 : Swc_UpdateManager (phase 9: catalog, backup, download, update sequence)
 *    loopTask  core 1, prio 1 : Rte_MainFunction (IVI serial), WebHost, Supabase poller
 */
#include "EcuM.h"
#include "Gw_Cfg.h"
#include "Gw_Secrets.h"
#include "Port.h"
#include "Can.h"
#include "CanIf.h"
#include "IoHwAb.h"
#include "Com.h"
#include "StbM.h"
#include "TimeSync.h"
#include "Cdd_DiagTester.h"
#include "Rte.h"
#include "SPIFFSManager.h"
#include "WiFiManager.h"
#include "WebHost.h"
#include "FileManager.h"
#include "UpdateCatalog.h"
#include "Dio.h"
#include <Arduino.h>

/* status LED: no Wi-Fi -> toggles every 500 ms, Wi-Fi connected -> toggles every 2 s */
static void EcuM_LedMainFunction(void)
{
    static uint32 lastToggle = 0u;
    static bool   ledOn = false;
    uint32 period = WiFiManager::isConnected() ? 2000u : 500u;
    uint32 now = millis();
    if (now - lastToggle >= period) {
        lastToggle = now;
        ledOn = !ledOn;
        Dio_WriteChannel(DIO_CH_LED, ledOn ? ((GW_LED_ACTIVE_HIGH != 0) ? STD_HIGH : STD_LOW)
                                            : ((GW_LED_ACTIVE_HIGH != 0) ? STD_LOW : STD_HIGH));
    }
}

static void EcuM_BswTask(void *)
{
    uint32 lastBusOff = 0u;
    for (;;) {
        Can_MainFunction_Read(10u);
        if (millis() - lastBusOff >= 200u) {
            lastBusOff = millis();
            Can_MainFunction_BusOff();
        }
    }
}

static bool EcuM_FileInUse(const char *path) { return Rte_Call_OtaManager_IsFileInUse(path) == TRUE; }

void EcuM_Init(void)
{
    Serial.setRxBufferSize(4096);                 /* settings lines from the Qt app are ~2 KB */
    Serial.begin(GW_IVI_SERIAL_BAUD);
    delay(500);
    Serial.println("\n=== ESP32 Gateway (AUTOSAR layered): CAN/UDS + IVI + Firmware Manager ===");

    /* ---- STARTUP I: MCAL ---- */
    Port_Init();
    Std_ReturnType canOk = Can_Init();
    Serial.printf("[EcuM] Can 500 kbit/s TX=GPIO%d RX=GPIO%d: %s\n", GW_CAN_TX_PIN, GW_CAN_RX_PIN, canOk == E_OK ? "OK" : "FAILED");

    /* ---- STARTUP II: ECU abstraction, services, CDD ---- */
    IoHwAb_Init();
    CanIf_Init();
    Com_Init();
    TimeSync_Init();
    Cdd_DiagTester_Init();
    if (!SPIFFSManager::begin()) { Serial.println("[EcuM] SPIFFS failed: OTA files unavailable"); }
    WebHost_Create(GW_HTTP_PORT);
    FileManager::setInUseChecker(EcuM_FileInUse);

    UpdateCatalog_Init();

    /* ---- STARTUP III: RTE + SWCs, BSW task ---- */
    Rte_Start();
    xTaskCreatePinnedToCore(EcuM_BswTask, "bsw", 4096, nullptr, 5, nullptr, 1);

    /* ---- Infra (connectivity): non-blocking, the vehicle network and the Qt link already run.
     *      mDNS is started in EcuM_MainFunction once the station is connected (phase 7). ---- */
    WiFiManager::begin(GW_WIFI_SSID, GW_WIFI_PASSWORD, GW_WIFI_TIMEOUT_MS);
    StbM_Init();
    SPIFFSManager::printInfo();
    WebHost_Start();
    /* phase 9: the Supabase table is read by Swc_UpdateManager (no automatic download any more) */

    Serial.println("=== RUN ===");
    Serial.printf("http://%s.local\n", GW_MDNS_HOSTNAME);
}

void EcuM_MainFunction(void)
{
    static bool mdnsStarted = false;
    if (!mdnsStarted && WiFiManager::isConnected()) {
        mdnsStarted = true;
        WiFiManager::setupMDNS(GW_MDNS_HOSTNAME);
    }
    Rte_MainFunction();
    WebHost_MainFunction();
    EcuM_LedMainFunction();
}

void EcuM_Reset(void)
{
    Serial.println("[EcuM] restart");
    Serial.flush();
    delay(100);
    ESP.restart();
}
