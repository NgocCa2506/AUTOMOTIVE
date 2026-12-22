#include "Update_Logic.h"
#include <string.h>
#include <stdio.h>

namespace Upd {

bool parseVersion(const char* s, Version& out)
{
    if (!s) return false;
    const char* p = s;
    for (const char* q = s; *q; ++q) if (*q == '-') p = q + 1;     /* "mcu1-1.2.3" */
    unsigned a, b, c; char tail;
    if (sscanf(p, "%u.%u.%u%c", &a, &b, &c, &tail) != 3 || a > 255 || b > 255 || c > 255) return false;
    out.v[0] = uint8_t(a); out.v[1] = uint8_t(b); out.v[2] = uint8_t(c);
    return true;
}

int compareVersion(const uint8_t a[3], const uint8_t b[3])
{
    for (int i = 0; i < 3; ++i) if (a[i] != b[i]) return int(a[i]) - int(b[i]);
    return 0;
}

bool versionUnknown(const uint8_t v[3]) { return v[0] == 0xFF && v[1] == 0xFF && v[2] == 0xFF; }

const char* resultText(Result r)
{
    switch (r) {
    case R_UPDATED:       return "Update complete";
    case R_KEPT_OLD:      return "Update failed, old version kept";
    case R_RESTORED:      return "Update failed, previous version restored";
    case R_NEEDS_SERVICE: return "Update and restore failed: service needed";
    case R_NO_BACKUP:     return "No backup of the running version";
    case R_NOT_READY:     return "Update file not ready";
    default:              return "";
    }
}

static void setMsg(Outcome& o, const char* m) { strncpy(o.msg, m, sizeof(o.msg) - 1); o.msg[sizeof(o.msg) - 1] = 0; }

static Outcome make(Result r, const uint8_t ver[3])
{
    Outcome o;
    memset(&o, 0, sizeof(o));
    o.result = r;
    if (ver) memcpy(o.ver, ver, 3); else memset(o.ver, 0xFF, 3);
    setMsg(o, resultText(r));
    return o;
}

static Outcome restore(IEnv& env, uint8_t ecu, const DiagTester::OtaHeader& bk, const Policy& p, Outcome o)
{
    env.onStep(ecu, "restoring");
    const uint8_t bv[3] = { bk.verMajor, bk.verMinor, bk.verPatch };
    DiagTester::OtaResult r = env.flash(ecu, SLOT_BACKUP);
    if (r.ok && env.trial(ecu, bv, p.trialMs)) {
        env.setInProgress(ecu, false);
        o.result = R_RESTORED;
        memcpy(o.ver, bv, 3);
    } else {
        o.result = R_NEEDS_SERVICE;                      /* in-progress mark kept -> recoverEcu() */
        memset(o.ver, 0xFF, 3);
        if (r.nrc) o.nrc = r.nrc;
    }
    setMsg(o, resultText(o.result));
    return o;
}

Outcome updateEcu(IEnv& env, uint8_t ecu, const Policy& p)
{
    DiagTester::OtaHeader bk, up;
    if (!env.verifyFile(ecu, SLOT_BACKUP, bk)) return make(R_NO_BACKUP, 0);
    const uint8_t bv[3] = { bk.verMajor, bk.verMinor, bk.verPatch };
    if (!env.verifyFile(ecu, SLOT_UPDATE, up) && !(env.refetchUpdate(ecu) && env.verifyFile(ecu, SLOT_UPDATE, up)))
        return make(R_NOT_READY, bv);
    const uint8_t uv[3] = { up.verMajor, up.verMinor, up.verPatch };

    Outcome o = make(R_NONE, bv);
    env.setInProgress(ecu, true);
    bool erased = false;
    for (uint8_t attempt = 0; attempt <= p.retries; ++attempt) {
        if (attempt > 0) {
            env.onStep(ecu, "retrying");
            if (!env.verifyFile(ecu, SLOT_UPDATE, up) && !(env.refetchUpdate(ecu) && env.verifyFile(ecu, SLOT_UPDATE, up)))
                break;                                    /* update file broken, cannot fetch -> restore */
        }
        o.attempts = uint8_t(attempt + 1);
        DiagTester::OtaResult r = env.flash(ecu, SLOT_UPDATE);
        if (r.nrc) o.nrc = r.nrc;
        if (r.ok) {
            env.onStep(ecu, "trial");
            if (env.trial(ecu, uv, p.trialMs)) {
                env.promoteUpdate(ecu);
                env.setInProgress(ecu, false);
                o.result = R_UPDATED;
                memcpy(o.ver, uv, 3);
                setMsg(o, resultText(o.result));
                return o;
            }
            erased = true;                                /* new firmware does not run: no retry */
            break;
        }
        if (r.failedStage >= DiagTester::OTA_ST_REBOOTING) {
            erased = true;                                /* written + CRC OK but does not start: same file */
            break;                                        /* would fail again -> restore at once        */
        }
        if (!erased && r.failedStage <= DiagTester::OTA_ST_ENTER_BOOT) {
            env.setInProgress(ecu, false);                /* flash untouched, old version runs */
            o.result = R_KEPT_OLD;
            setMsg(o, resultText(o.result));
            return o;
        }
        erased = true;
    }
    return restore(env, ecu, bk, p, o);
}

Outcome recoverEcu(IEnv& env, uint8_t ecu, const Policy& p)
{
    DiagTester::OtaHeader bk;
    if (!env.verifyFile(ecu, SLOT_BACKUP, bk)) return make(R_NEEDS_SERVICE, 0);
    return restore(env, ecu, bk, p, make(R_NONE, 0));
}

bool catalogRow(int ecuCol, const char* versionCol, const char* name, uint8_t& ecu, Version& ver)
{
    ecu = 0;
    if (ecuCol >= 1 && ecuCol <= 3) ecu = uint8_t(ecuCol);
    const char* m = name ? strstr(name, "mcu") : 0;
    if (ecu == 0 && m && m[3] >= '1' && m[3] <= '3') ecu = uint8_t(m[3] - '0');
    if (ecu == 0) return false;
    if (versionCol && parseVersion(versionCol, ver)) return true;
    const char* v = name ? strstr(name, "_v") : 0;
    if (!v) return false;
    char buf[16]; size_t n = 0;
    for (const char* p = v + 2; *p && n < sizeof(buf) - 1; ++p) {
        if ((*p >= '0' && *p <= '9') || *p == '.') buf[n++] = *p; else break;
    }
    while (n > 0 && buf[n - 1] == '.') --n;          /* "1.0.1.bin" -> "1.0.1" */
    buf[n] = 0;
    return parseVersion(buf, ver);
}

uint8_t updateOrder(const bool selected[4], uint8_t out[3])
{
    static const uint8_t order[3] = { 1, 3, 2 };
    uint8_t n = 0;
    for (uint8_t i = 0; i < 3; ++i) if (selected[order[i]]) out[n++] = order[i];
    return n;
}

} // namespace Upd
