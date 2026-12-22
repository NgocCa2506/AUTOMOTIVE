#pragma once
#include <Arduino.h>
class WiFiClient { public: int available() { return 0; } int read(uint8_t*, size_t) { return 0; } bool connected() { return false; } size_t readBytes(uint8_t*, size_t) { return 0; } };
class WiFiClientSecure : public WiFiClient { public: void setInsecure() {} void setTimeout(int) {} };
