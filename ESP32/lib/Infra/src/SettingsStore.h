/**
 * @file    SettingsStore.h
 * @brief   [Infra, non-AUTOSAR] NVS storage of the Qt app settings (one JSON string,
 *          Preferences namespace "ivi", key "settings"). Used through Rte_Call_SettingsStore_*.
 */
#ifndef SETTINGS_STORE_H
#define SETTINGS_STORE_H

#include <stdint.h>
#include <stddef.h>

uint16_t SettingsStore_Load(char *buf, uint16_t max);   /* length, 0 = nothing stored */
bool     SettingsStore_Save(const char *json);

/* Phase 8: binary blobs in the same namespace (notifications) */
size_t   SettingsStore_LoadBlob(const char *key, uint8_t *buf, size_t max);   /* 0 = nothing */
bool     SettingsStore_SaveBlob(const char *key, const uint8_t *buf, size_t len);

#endif
