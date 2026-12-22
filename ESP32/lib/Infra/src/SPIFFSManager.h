#ifndef SPIFFS_MANAGER_H
#define SPIFFS_MANAGER_H

#include <Arduino.h>
#include <SPIFFS.h>

class SPIFFSManager {
public:
    static bool begin();
    static void printInfo();
    static void listFiles();
    static size_t getTotalBytes();
    static size_t getUsedBytes();
    static size_t getFreeBytes();
};

#endif
