#include "SupabasePoller.h"
#include "UpdateCatalog.h"
#include "Update_Logic.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>
#include "Gw_Cfg.h"
#include "Gw_Secrets.h"

bool SupabasePoller::fetchCatalog()
{
    if (!WiFiManager::isConnected()) { return false; }

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(10);
    HTTPClient http;
    /* GW_SUPABASE_REST_URL = .../bin_files?select=*&order=created_at.desc */
    if (!http.begin(client, String(GW_SUPABASE_REST_URL))) { return false; }
    http.addHeader("apikey", GW_SUPABASE_API_KEY);
    int code = http.GET();
    if (code != HTTP_CODE_OK) {
        Serial.printf("[Catalog] HTTP %d\n", code);
        http.end();
        return false;
    }
    String payload = http.getString();
    http.end();

    DynamicJsonDocument doc(16384);
    if (deserializeJson(doc, payload) || !doc.is<JsonArray>()) {
        Serial.println("[Catalog] JSON error");
        return false;
    }
    static CatalogEntry list[CATALOG_MAX_ENTRIES];
    uint8_t n = 0;
    for (JsonObject row : doc.as<JsonArray>()) {
        if (n >= CATALOG_MAX_ENTRIES) break;
        if (row["hidden"] | false) continue;                 /* hidden by the admin (kept for backups) */
        const char *url = row["file_url"] | "";
        if (strlen(url) == 0 || strlen(url) >= CATALOG_URL_LEN) continue;
        uint8_t ecu = 0;
        Upd::Version v;
        if (!Upd::catalogRow(row["ecu"] | 0, row["version"] | "", row["name"] | "", ecu, v)) continue;
        CatalogEntry &e = list[n++];
        e.ecu = ecu;
        memcpy(e.ver, v.v, 3);
        memset(e.url, 0, sizeof(e.url));
        strncpy(e.url, url, CATALOG_URL_LEN - 1);
    }
    UpdateCatalog_Replace(list, n);
    return true;
}

#include "InfraApi.h"
bool Infra_CatalogRefresh(void) { return SupabasePoller::fetchCatalog(); }
