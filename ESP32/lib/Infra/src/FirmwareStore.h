/**
 * @file    FirmwareStore.h
 * @brief   [Infra, non-AUTOSAR] read access to OTA files in SPIFFS for Swc_OtaManager
 *          (through Rte_Call_FirmwareStore_*). One file open at a time.
 */
#ifndef FIRMWARE_STORE_H
#define FIRMWARE_STORE_H

#include "DiagTester_OtaImage.h"
#include "DiagTester_Backup.h"

bool                    FirmwareStore_Exists(const char* path);
DiagTester::IOtaSource* FirmwareStore_Open(const char* path);
void                    FirmwareStore_Close(void);

/* phase 9: firmware backup / update files */
bool                    FirmwareStore_Remove(const char* path);
bool                    FirmwareStore_Rename(const char* from, const char* to);
/** sequential writer (backup made with UDS 0x23); begin() truncates, end(commit) renames tmp -> path */
DiagTester::IBackupSink* FirmwareStore_BeginWrite(const char* path);
bool                    FirmwareStore_EndWrite(bool commit);

#endif
