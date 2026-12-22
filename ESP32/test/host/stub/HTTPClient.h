#pragma once
#include <Arduino.h>
#include <WiFiClientSecure.h>
#define HTTP_CODE_OK 200
class HTTPClient { public: bool begin(WiFiClientSecure&, const String&) { return true; } bool begin(const String&) { return true; } void addHeader(const char*, const String&) {}
  void addHeader(const String&, const String&) {} int GET() { return 200; } int PATCH(const String&) { return 200; } int sendRequest(const char*, const String&) { return 200; } String getString() { return String(); }
  int getSize() { return 0; } WiFiClient* getStreamPtr() { return nullptr; } void end() {} void setTimeout(int) {} void setConnectTimeout(int) {} bool connected() { return false; } void setFollowRedirects(int) {} String errorToString(int) { return String(); } };
#define HTTPC_STRICT_FOLLOW_REDIRECTS 1
