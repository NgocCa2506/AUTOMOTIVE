#pragma once
#include <cstddef>
class Preferences { public: bool begin(const char*, bool) { return true; } void end() {} bool getBool(const char*, bool d) { return d; } size_t putBool(const char*, bool) { return 1; }
  size_t getString(const char*, char*, size_t) { return 0; } size_t putString(const char*, const char* v) { return __builtin_strlen(v); }
  size_t getBytesLength(const char*) { return 0; } size_t getBytes(const char*, void*, size_t) { return 0; } size_t putBytes(const char*, const void*, size_t n) { return n; } };
