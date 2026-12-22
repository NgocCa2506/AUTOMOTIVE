#include "WiFiManager.h"
#include <WiFi.h>
#include <ESPmDNS.h>

void WiFiManager::begin(const char* ssid, const char* password, uint32_t timeoutMs) {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid, password);
    Serial.print("Đang kết nối Wi-Fi");

    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
        delay(500);
        Serial.print(".");
    }
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("\n[WiFi] đang kết nối nền - mạng CAN và app Qt vẫn chạy");
        return;
    }

    Serial.println("\n✓ Đã kết nối Wi-Fi thành công!");
    Serial.print("ESP32 IP: ");
    Serial.println(WiFi.localIP());
}

bool WiFiManager::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

void WiFiManager::setupMDNS(const char* hostname) {
    if (!MDNS.begin(hostname)) {
        Serial.println("✗ Lỗi khởi động mDNS!");
    } else {
        Serial.println("✓ mDNS đã khởi động!");
        Serial.printf("Truy cập qua: http://%s.local\n", hostname);
        MDNS.addService("http", "tcp", 80);
    }
}
