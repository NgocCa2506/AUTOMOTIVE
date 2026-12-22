#include "SettingsStore.h"
#include <Preferences.h>
#include <string.h>

uint16_t SettingsStore_Load(char *buf, uint16_t max)
{
    Preferences p;
    if (!p.begin("ivi", true)) { return 0; }
    size_t n = p.getString("settings", buf, max);   /* includes the terminating 0 */
    p.end();
    return (n > 1u) ? (uint16_t)(n - 1u) : 0u;
}

bool SettingsStore_Save(const char *json)
{
    Preferences p;
    if (!p.begin("ivi", false)) { return false; }
    size_t n = p.putString("settings", json);
    p.end();
    return n == strlen(json);
}

size_t SettingsStore_LoadBlob(const char *key, uint8_t *buf, size_t max)
{
    Preferences p;
    if (!p.begin("ivi", true)) { return 0; }
    size_t n = p.getBytesLength(key);
    if (n == 0 || n > max) { p.end(); return 0; }
    n = p.getBytes(key, buf, n);
    p.end();
    return n;
}

bool SettingsStore_SaveBlob(const char *key, const uint8_t *buf, size_t len)
{
    Preferences p;
    if (!p.begin("ivi", false)) { return false; }
    size_t n = p.putBytes(key, buf, len);
    p.end();
    return n == len;
}
