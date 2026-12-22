/**
 * @file    UpdateCatalog.h
 * @brief   [Infra, non-AUTOSAR] firmware versions available on Supabase (phase 9).
 *          Filled by SupabasePoller::fetchCatalog() (table bin_files: ecu, version, file_url, name,
 *          hidden). Read by Swc_UpdateManager through Rte_Call_Catalog_*. Thread safe (mutex).
 */
#ifndef UPDATE_CATALOG_H
#define UPDATE_CATALOG_H

#include <stdint.h>

#define CATALOG_MAX_ENTRIES   24
#define CATALOG_URL_LEN       200

struct CatalogEntry {
    uint8_t ecu;
    uint8_t ver[3];
    char    url[CATALOG_URL_LEN];
};

void     UpdateCatalog_Init(void);
void     UpdateCatalog_Replace(const CatalogEntry* list, uint8_t n);   /* whole table after a fetch */
bool     UpdateCatalog_Latest(uint8_t ecu, CatalogEntry& out);        /* highest version of the ECU */
bool     UpdateCatalog_Find(uint8_t ecu, const uint8_t ver[3], CatalogEntry& out);
uint32_t UpdateCatalog_Revision(void);
bool     UpdateCatalog_Valid(void);                                    /* at least 1 successful fetch */

#endif
