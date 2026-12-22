#include "SPIFFSManager.h"

bool SPIFFSManager::begin() {
    if (!SPIFFS.begin(true)) {
        Serial.println("✗ Lỗi khởi tạo SPIFFS!");
        return false;
    }
    Serial.println("✓ SPIFFS đã sẵn sàng");
    return true;
}

void SPIFFSManager::printInfo() {
    Serial.printf("SPIFFS Total: %d bytes\n", SPIFFS.totalBytes());
    Serial.printf("SPIFFS Used: %d bytes\n", SPIFFS.usedBytes());
    Serial.printf("SPIFFS Free: %d bytes\n", SPIFFS.totalBytes() - SPIFFS.usedBytes());
}

void SPIFFSManager::listFiles() {
    Serial.println("\n=== Danh sách file trong SPIFFS ===");

    File root = SPIFFS.open("/");
    if (!root || !root.isDirectory()) {
        Serial.println("✗ Không thể mở thư mục root");
        return;
    }

    File file = root.openNextFile();
    int count = 0;

    while (file) {
        Serial.print("  ");
        Serial.print(file.name());
        Serial.print(" - ");
        Serial.print(file.size());
        Serial.println(" bytes");

        count++;
        file = root.openNextFile();
    }

    if (count == 0) {
        Serial.println("  (Trống)");
    } else {
        Serial.println("Total: " + String(count) + " file(s)");
    }
}

size_t SPIFFSManager::getTotalBytes() {
    return SPIFFS.totalBytes();
}

size_t SPIFFSManager::getUsedBytes() {
    return SPIFFS.usedBytes();
}

size_t SPIFFSManager::getFreeBytes() {
    return SPIFFS.totalBytes() - SPIFFS.usedBytes();
}
