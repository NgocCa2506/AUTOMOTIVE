#pragma once
#include <Arduino.h>
#define FILE_WRITE "w"
class File { public: operator bool() const { return true; } size_t size() { return 0; } size_t position() { return 0; } bool seek(uint32_t) { return true; }
  size_t read(uint8_t*, size_t n) { return n; } int read() { return 0; } size_t write(const uint8_t*, size_t n) { return n; } void close() {} const char* name() { return ""; }
  File openNextFile() { return File(); } bool isDirectory() { return true; } int available() { return 0; } };
class SPIFFSFS { public: File open(const char*, const char* = "r") { return File(); } File open(const String&, const char* = "r") { return File(); }
  bool exists(const char*) { return true; } bool exists(const String&) { return true; } bool remove(const String&) { return true; } bool remove(const char*) { return true; } bool rename(const String&, const String&) { return true; } bool rename(const char*, const char*) { return true; }
  bool begin(bool) { return true; } size_t totalBytes() { return 0; } size_t usedBytes() { return 0; } };
extern SPIFFSFS SPIFFS;
