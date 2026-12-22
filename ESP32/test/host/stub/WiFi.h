#pragma once
#include <Arduino.h>
#define WL_CONNECTED 3
#define WIFI_STA 1
struct IPAddress { String toString() const { return String(); } };
class WiFiClass { public: bool isConnected() { return true; } IPAddress localIP() { return IPAddress(); } void mode(int) {} void begin(const char*, const char*) {}
  int status() { return WL_CONNECTED; } void setAutoReconnect(bool) {} };
extern WiFiClass WiFi;
