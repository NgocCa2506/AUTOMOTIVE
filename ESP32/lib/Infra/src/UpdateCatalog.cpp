#include "UpdateCatalog.h"
#include <Arduino.h>
#include <string.h>

namespace {
SemaphoreHandle_t cat_mx;
CatalogEntry      cat_list[CATALOG_MAX_ENTRIES];
uint8_t           cat_n;
uint32_t          cat_rev;
bool              cat_valid;

int cmpVer(const uint8_t a[3], const uint8_t b[3])
{
    for (int i = 0; i < 3; ++i) if (a[i] != b[i]) return int(a[i]) - int(b[i]);
    return 0;
}
}

void UpdateCatalog_Init(void) { cat_mx = xSemaphoreCreateMutex(); cat_n = 0; cat_rev = 0; cat_valid = false; }

void UpdateCatalog_Replace(const CatalogEntry* list, uint8_t n)
{
    if (n > CATALOG_MAX_ENTRIES) n = CATALOG_MAX_ENTRIES;
    xSemaphoreTake(cat_mx, portMAX_DELAY);
    bool same = (n == cat_n) && (memcmp(cat_list, list, sizeof(CatalogEntry) * n) == 0);
    memcpy(cat_list, list, sizeof(CatalogEntry) * n);
    cat_n = n;
    if (!same) ++cat_rev;
    cat_valid = true;
    xSemaphoreGive(cat_mx);
}

bool UpdateCatalog_Latest(uint8_t ecu, CatalogEntry& out)
{
    bool found = false;
    xSemaphoreTake(cat_mx, portMAX_DELAY);
    for (uint8_t i = 0; i < cat_n; ++i)
        if (cat_list[i].ecu == ecu && (!found || cmpVer(cat_list[i].ver, out.ver) > 0)) { out = cat_list[i]; found = true; }
    xSemaphoreGive(cat_mx);
    return found;
}

bool UpdateCatalog_Find(uint8_t ecu, const uint8_t ver[3], CatalogEntry& out)
{
    bool found = false;
    xSemaphoreTake(cat_mx, portMAX_DELAY);
    for (uint8_t i = 0; i < cat_n && !found; ++i)
        if (cat_list[i].ecu == ecu && cmpVer(cat_list[i].ver, ver) == 0) { out = cat_list[i]; found = true; }
    xSemaphoreGive(cat_mx);
    return found;
}

uint32_t UpdateCatalog_Revision(void) { return cat_rev; }
bool     UpdateCatalog_Valid(void)    { return cat_valid; }
