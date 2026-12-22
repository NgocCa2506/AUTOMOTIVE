/**
 * @file    SupabasePoller.h
 * @brief   [Infra, non-AUTOSAR] reads the firmware table of Supabase (phase 9).
 *          Phase 9: rows are NOT downloaded automatically any more (old flag = 1 behaviour removed):
 *          fetchCatalog() fills UpdateCatalog; Swc_UpdateManager offers newer versions to the user.
 *          Called from the update task (blocking HTTPS, ~1 s).
 */
#ifndef SUPABASE_POLLER_H
#define SUPABASE_POLLER_H

#include <Arduino.h>

class SupabasePoller {
public:
    static bool fetchCatalog();     /* true: table read (catalog replaced) */
};

#endif
