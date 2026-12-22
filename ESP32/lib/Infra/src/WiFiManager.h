/**
 * @file    WiFiManager.h
 * @brief   [Infra, non-AUTOSAR] Wi-Fi station + mDNS.
 */
#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>

class WiFiManager {
public:
    // Waits at most timeoutMs, then continues (Wi-Fi keeps reconnecting in the background).
    static void begin(const char* ssid, const char* password, uint32_t timeoutMs = 20000);
    static bool isConnected();
    static void setupMDNS(const char* hostname);
};

#endif
