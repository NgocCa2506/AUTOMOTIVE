#pragma once
#include <Arduino.h>
#include <SPIFFS.h>
enum HTTPMethod { HTTP_ANY, HTTP_GET, HTTP_POST, HTTP_DELETE, HTTP_OPTIONS };
class WebServer { public: WebServer(int) {} typedef std::function<void(void)> THandlerFunction;
  void on(const char*, HTTPMethod, THandlerFunction) {} void onNotFound(THandlerFunction) {} void begin() {} void handleClient() {}
  String arg(const char*) { return String(); } bool hasArg(const char*) { return false; } void send(int, const char* = "", const String& = String()) {}
  void send(int, const char*, const char*) {} void streamFile(File&, const char*) {} void sendHeader(const char*, const String&) {} HTTPMethod method() { return HTTP_GET; } String uri() { return String(); } };
