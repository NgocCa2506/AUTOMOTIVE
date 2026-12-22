/**
 * @file    DiagTester_Backup.h
 * @brief   [CDD] Firmware backup of a running ECU (phase 9): reads App Header + Application with
 *          UDS 0x23 ReadMemoryByAddress. The flash area 0x08004400.. is byte for byte an OTA file
 *          ([Header 1 KB][App]), so the result is checked with otaImageCheck() like any OTA file.
 *
 *  Sequence: 22 F1A0 (must be App) -> 10 03 -> 23 24 <addr> <len> (32 B header, then 256 B blocks)
 *            -> 10 01. ECU flash content is never modified.
 */
#ifndef DIAGTESTER_BACKUP_H
#define DIAGTESTER_BACKUP_H

#include "DiagTester_Uds.h"
#include "DiagTester_OtaImage.h"

namespace DiagTester {

/** Destination of the backup (SPIFFS file on the ESP32, memory on the PC). */
class IBackupSink {
public:
    virtual ~IBackupSink() {}
    virtual bool begin(uint32_t totalSize) = 0;
    virtual bool write(uint32_t offset, const uint8_t* data, uint32_t len) = 0;
};

enum BackupError {
    BACKUP_OK = 0, BACKUP_NO_ANSWER, BACKUP_NOT_APP, BACKUP_SESSION, BACKUP_READ, BACKUP_HEADER, BACKUP_SINK
};
const char* backupErrorText(BackupError e);

static const uint16_t BACKUP_BLOCK = 256;

/** hdrOut: header of the backup (ECU id, version, size) on success. progress may be null. */
BackupError readFirmware(Uds& uds, uint8_t ecu, IBackupSink& sink, OtaHeader& hdrOut,
                         void (*progress)(uint32_t done, uint32_t total) = 0);

} // namespace DiagTester

#endif
