/* [TEST ONLY] Minimal Arduino-ESP32 API for the host syntax/type check of the gateway (make -C test/host check). */
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <functional>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT 0
#define HEX 16
class __FlashStringHelper;
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define pgm_read_ptr(p) (*(const void* const*)(p))
#define PROGMEM
typedef unsigned char byte;
class String {
public:
    std::string s;
    String() {}
    String(const char* c) : s(c ? c : "") {}
    String(const std::string& x) : s(x) {}
    String(char c) : s(1, c) {}
    String(int v, int base = 10) { char b[32]; snprintf(b, sizeof b, base == 16 ? "%x" : "%d", v); s = b; }
    String(unsigned v, int base = 10) { char b[32]; snprintf(b, sizeof b, base == 16 ? "%x" : "%u", v); s = b; }
    String(long v) { s = std::to_string(v); }
    String(unsigned long v) { s = std::to_string(v); }
    String(double v) { s = std::to_string(v); }
    const char* c_str() const { return s.c_str(); }
    unsigned length() const { return unsigned(s.size()); }
    bool startsWith(const char* p) const { return s.rfind(p, 0) == 0; }
    bool endsWith(const char* p) const { size_t n = strlen(p); return s.size() >= n && s.compare(s.size() - n, n, p) == 0; }
    int indexOf(const char* p) const { size_t r = s.find(p); return r == std::string::npos ? -1 : int(r); }
    void trim() {}
    long toInt() const { return atol(s.c_str()); }
    void reserve(unsigned) {}
    bool concat(const char* c) { s += c; return true; }
    bool concat(const char* c, unsigned n) { s.append(c, n); return true; }
    bool concat(char c) { s += c; return true; }
    String& operator+=(const String& o) { s += o.s; return *this; }
    String& operator+=(const char* o) { s += o; return *this; }
    String& operator+=(char c) { s += c; return *this; }
    bool operator==(const char* o) const { return s == o; }
    bool operator!=(const char* o) const { return s != o; }
    bool operator==(const String& o) const { return s == o.s; }
    bool operator!=(const String& o) const { return s != o.s; }
    char operator[](unsigned i) const { return s[i]; }
    String substring(unsigned a, unsigned b = 0xFFFFFFFFu) const { return String(s.substr(a, b == 0xFFFFFFFFu ? std::string::npos : b - a)); }
    int lastIndexOf(char c) const { size_t r = s.rfind(c); return r == std::string::npos ? -1 : int(r); }
    int indexOf(char c) const { size_t r = s.find(c); return r == std::string::npos ? -1 : int(r); }
};
inline String operator+(const String& a, const String& b) { return String(a.s + b.s); }
inline String operator+(const char* a, const String& b) { return String(std::string(a) + b.s); }
inline String operator+(const String& a, const char* b) { return String(a.s + b); }
class HardwareSerial {
public:
    void begin(unsigned long) {} void setRxBufferSize(size_t) {} void flush() {}
    size_t print(const char*) { return 0; } size_t print(const String&) { return 0; }
    size_t println(const char* = "") { return 0; } size_t println(const String&) { return 0; }
    template <class T> size_t println(const T&) { return 0; } template <class T> size_t print(const T&) { return 0; }
    int printf(const char*, ...) { return 0; }
    size_t write(const uint8_t*, size_t n) { return n; }
    int available() { return 0; } int read() { return -1; }
};
extern HardwareSerial Serial;
class EspClass { public: void restart() {} };
extern EspClass ESP;
unsigned long millis();
template <class A, class B> auto min(A a, B b) -> decltype(a < b ? a : b) { return a < b ? a : b; }
void delay(unsigned long);
void pinMode(int, int);
void digitalWrite(int, int);
int digitalRead(int);
typedef void* QueueHandle_t; typedef void* SemaphoreHandle_t; typedef void* TaskHandle_t; typedef uint32_t TickType_t;
typedef int BaseType_t;
#define pdTRUE 1
#define pdPASS 1
#define portMAX_DELAY 0xFFFFFFFFu
#define pdMS_TO_TICKS(x) ((TickType_t)(x))
QueueHandle_t xQueueCreate(int, int); BaseType_t xQueueReceive(QueueHandle_t, void*, TickType_t);
BaseType_t xQueueSend(QueueHandle_t, const void*, TickType_t); BaseType_t xQueueReset(QueueHandle_t);
SemaphoreHandle_t xSemaphoreCreateMutex(); BaseType_t xSemaphoreTake(SemaphoreHandle_t, TickType_t); BaseType_t xSemaphoreGive(SemaphoreHandle_t);
BaseType_t xTaskCreatePinnedToCore(void (*)(void*), const char*, uint32_t, void*, int, TaskHandle_t*, int);
void vTaskDelete(TaskHandle_t); void vTaskDelay(TickType_t);
typedef struct { int x; } portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED {0}
#define portENTER_CRITICAL(m) (void)(m)
#define portEXIT_CRITICAL(m) (void)(m)
inline size_t strlcpy(char* d, const char* s, size_t n) { size_t l = strlen(s); if (n) { size_t c = l < n - 1 ? l : n - 1; memcpy(d, s, c); d[c] = 0; } return l; }
void configTime(long, int, const char*, const char*);
