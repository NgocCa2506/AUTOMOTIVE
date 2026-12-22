#ifndef FIRMWARE_DOWNLOADER_H
#define FIRMWARE_DOWNLOADER_H

#include <Arduino.h>

class FirmwareDownloader {
public:
    static void downloadAndSave(String firmwareUrl, String version, String filename);
    /** phase 9: download to 'path' (via path + ".tmp", renamed when complete). true = complete */
    static bool downloadTo(const String& url, const char* path);
};

#endif
