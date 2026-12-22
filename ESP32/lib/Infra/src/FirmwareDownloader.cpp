#include "FirmwareDownloader.h"
#include <SPIFFSManager.h>
#include <WiFiManager.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <SPIFFS.h>

void FirmwareDownloader::downloadAndSave(String firmwareUrl, String version, String filename) {
    Serial.println("\n=== Bắt đầu tải firmware ===");
    Serial.println("URL: " + firmwareUrl);

    if (!WiFiManager::isConnected()) {
        Serial.println("✗ WiFi mất kết nối!");
        return;
    }

    String filepath = "/firmware_v" + version + ".bin";
    Serial.println("Lưu vào: " + filepath);

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(30);

    HTTPClient http;
    http.setTimeout(30000);
    http.setConnectTimeout(15000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    if (!http.begin(client, firmwareUrl)) {
        Serial.println("✗ Không thể khởi tạo HTTP!");
        return;
    }

    int httpCode = http.GET();
    Serial.println("HTTP Code: " + String(httpCode));

    if (httpCode == HTTP_CODE_OK) {
        int fileSize = http.getSize();
        Serial.println("File size: " + String(fileSize) + " bytes");

        size_t freeSpace = SPIFFSManager::getFreeBytes();
        if (fileSize > 0 && (size_t)fileSize > freeSpace) {   /* -1 = chunked, size unknown */
            Serial.printf("✗ Không đủ dung lượng! Cần: %d, Còn: %d\n", fileSize, freeSpace);
            http.end();
            return;
        }

        File file = SPIFFS.open(filepath, FILE_WRITE);
        if (!file) {
            Serial.println("✗ Không thể tạo file!");
            http.end();
            return;
        }

        WiFiClient* stream = http.getStreamPtr();
        uint8_t buff[512];
        size_t totalWritten = 0;
        int lastPercent = 0;

        Serial.println("Đang tải...");
        while (http.connected() && (fileSize < 0 || totalWritten < (size_t)fileSize)) {
            size_t availableSize = stream->available();
            if (availableSize) {
                int bytesRead = stream->readBytes(buff, min(availableSize, sizeof(buff)));
                size_t written = file.write(buff, bytesRead);
                totalWritten += written;

                int percent = (fileSize > 0) ? (totalWritten * 100 / fileSize) : 0;
                if (percent >= lastPercent + 10) {
                    Serial.printf("  %d%% (%d/%d bytes)\n", percent, totalWritten, fileSize);
                    lastPercent = percent;
                }
            }
            delay(1);
        }

        file.close();
        Serial.printf("✓ Tải xong! Đã lưu %d bytes\n", totalWritten);

    } else {
        Serial.println("✗ Lỗi HTTP: " + String(httpCode));
        if (httpCode > 0) {
            String response = http.getString();
            Serial.println("Response: " + response.substring(0, 200));
        }
    }

    http.end();
}

bool FirmwareDownloader::downloadTo(const String& url, const char* path)
{
    if (!WiFiManager::isConnected()) { return false; }
    String tmp = String(path) + ".tmp";
    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(30);
    HTTPClient http;
    http.setTimeout(30000);
    http.setConnectTimeout(15000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    if (!http.begin(client, url)) { return false; }
    int code = http.GET();
    if (code != HTTP_CODE_OK) { http.end(); Serial.printf("[Download] HTTP %d\n", code); return false; }
    int size = http.getSize();
    if (size > 0 && (size_t)size > SPIFFSManager::getFreeBytes()) { http.end(); return false; }
    File f = SPIFFS.open(tmp, FILE_WRITE);
    if (!f) { http.end(); return false; }
    WiFiClient *stream = http.getStreamPtr();
    uint8_t buf[512];
    size_t total = 0;
    uint32_t last = millis();
    while (http.connected() && (size < 0 || total < (size_t)size)) {
        size_t av = stream->available();
        if (av) {
            int r = stream->readBytes(buf, min(av, sizeof(buf)));
            if (r <= 0 || f.write(buf, r) != (size_t)r) { break; }
            total += (size_t)r;
            last = millis();
        } else if (millis() - last > 15000u) {
            break;                                           /* stalled */
        } else {
            delay(1);
        }
    }
    f.close();
    http.end();
    bool ok = (size < 0) ? (total > 0) : (total == (size_t)size);
    if (ok) {
        SPIFFS.remove(path);
        ok = SPIFFS.rename(tmp, path);
    }
    if (!ok) SPIFFS.remove(tmp);
    Serial.printf("[Download] %s %u B -> %s\n", ok ? "OK" : "FAILED", (unsigned)total, path);
    return ok;
}

#include "InfraApi.h"
bool Infra_Download(const char *url, const char *path) { return FirmwareDownloader::downloadTo(String(url), path); }
