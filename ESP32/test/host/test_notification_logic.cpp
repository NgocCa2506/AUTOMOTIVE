/* [TEST ONLY] Unit test of lib/Swc/src/Notification_Logic (phase 8). */
#include <cstdio>
#include <cstring>
#include "Notification_Logic.h"
using namespace Notif;

static int pass = 0, fail = 0;
#define CHECK(c, m) do { if (c) { ++pass; printf("  [PASS] %s\n", m); } else { ++fail; printf("  [FAIL] %s (line %d)\n", m, __LINE__); } } while (0)

static DtcInfo dtc(uint32_t code, uint8_t status, uint8_t occ, uint32_t last = NOTIF_TS_NONE, uint8_t pos = NOTIF_POS_NONE)
{
    DtcInfo d; memset(&d, 0, sizeof d);
    d.dtc = code; d.status = status; d.occurrence = occ; d.firstTs = last; d.lastTs = last; d.pos = pos;
    d.ffValid = true; d.ff[0] = 0x09; d.ff[1] = 0xCC;
    return d;
}

int main()
{
    printf("== ESP32 Notification_Logic ==\n");
    Store s;
    CHECK(s.count() == 0 && s.unread() == 0, "empty");

    printf("-- DTC\n");
    DtcInfo a[2] = { dtc(0x912013, 0x2F, 1, 1000, 1) };
    CHECK(s.syncEcuDtcs(1, a, 1, 50) && s.count() == 1 && s.unread() == 1, "new DTC -> 1 unread item");
    const Item& i0 = s.at(0);
    CHECK(i0.kind == KIND_DTC && i0.ecu == 1 && i0.dtc == 0x912013 && i0.active && i0.time == 1000 && i0.pos == 1 && i0.ffValid,
          "item: ECU1 912013 active, time = ECU last failure, tire FR, freeze frame");
    uint16_t id = i0.id;
    CHECK(!s.syncEcuDtcs(1, a, 1, 60), "same data again -> no change (no push / no NVS write)");
    CHECK(s.markRead(id) && s.unread() == 0 && !s.markRead(id), "mark read once");
    a[0].status = 0x2E;                                    /* TF cleared: healed */
    CHECK(s.syncEcuDtcs(1, a, 1, 70) && !s.at(0).active && s.at(0).read, "DTC healed -> inactive ('Đã hết'), stays read");
    a[0].status = 0x2F; a[0].occurrence = 2; a[0].lastTs = 2000;
    CHECK(s.syncEcuDtcs(1, a, 1, 80) && s.at(0).active && !s.at(0).read && s.at(0).time == 2000 && s.at(0).id == id,
          "fails again (occ 2) -> active, unread, new time, same id");
    DtcInfo b[1] = { dtc(0x921013, 0x2F, 1) };
    s.syncEcuDtcs(2, b, 1, 90);
    CHECK(s.count() == 2 && s.at(0).ecu == 2 && s.at(0).time == 90, "DTC of ECU2 without time -> gateway time, on top");
    CHECK(s.syncEcuDtcs(1, a, 0, 100) && s.count() == 1 && s.at(0).ecu == 2, "ECU1 reports no DTC (cleared by tester) -> its items removed");
    s.syncEcuDtcs(1, a, 1, 110);
    CHECK(s.removeDtcsOfEcu(1) && s.count() == 1 && !s.removeDtcsOfEcu(1), "removeDtcsOfEcu (after 14 FFFFFF)");

    printf("-- battery / ECU / OTA\n");
    CHECK(s.batteryLow(18, 200) && s.at(0).kind == KIND_BATTERY && s.at(0).value == 18 && s.at(0).active && !s.at(0).read, "battery low");
    uint32_t rev = s.revision();
    CHECK(!s.batteryLow(18, 210) && s.revision() == rev, "same percent -> nothing");
    s.markAllRead();
    CHECK(s.batteryLow(17, 220) && s.at(0).read && s.at(0).value == 17, "same episode, lower % -> value updated, stays read");
    CHECK(s.batteryOk() && !s.at(0).active && !s.batteryOk(), "battery ok -> inactive");
    CHECK(s.batteryLow(15, 300) && s.count() == 2 && !s.at(0).read && s.at(0).active, "new episode -> same item, unread again");
    CHECK(s.ecuLost(3, 400) && s.at(0).kind == KIND_ECU && s.at(0).ecu == 3 && !s.ecuLost(3, 410), "ECU3 lost once");
    CHECK(s.ecuBack(3) && !s.at(0).active, "ECU3 back -> inactive");
    uint8_t v[3] = { 1, 0, 1 };
    CHECK(s.addOta(1, true, v, "Update complete", 500) && s.at(0).kind == KIND_OTA && s.at(0).value == 1 && strcmp(s.at(0).msg, "Update complete") == 0,
          "OTA result item");
    char longMsg[100]; memset(longMsg, 'x', 99); longMsg[99] = 0;
    s.addOta(2, false, v, longMsg, 510);
    CHECK(strlen(s.at(0).msg) == NOTIF_MSG_LEN - 1, "long message truncated");

    printf("-- capacity 10\n");
    Store c;
    for (uint8_t k = 0; k < 10; ++k) c.addOta(1, true, v, "x", k);
    c.markRead(c.at(9).id);                               /* oldest read */
    c.markRead(c.at(5).id);
    uint16_t oldest = c.at(9).id, mid = c.at(5).id, unreadOldest = c.at(8).id;
    c.addOta(1, true, v, "11", 100);
    bool hasOldest = false, hasMid = false, hasU = false;
    for (uint8_t k = 0; k < c.count(); ++k) { hasOldest |= c.at(k).id == oldest; hasMid |= c.at(k).id == mid; hasU |= c.at(k).id == unreadOldest; }
    CHECK(c.count() == 10 && !hasOldest && hasMid && hasU, "full: the oldest READ item is dropped first");
    Store d;
    for (uint8_t k = 0; k < 9; ++k) d.addOta(1, true, v, "x", k);
    DtcInfo act = dtc(0x913098, 0x2F, 1);
    d.syncEcuDtcs(1, &act, 1, 9);                         /* active, unread, at top */
    for (uint8_t k = 0; k < 15; ++k) d.addOta(1, true, v, "y", 20 + k);
    bool dtcKept = false;
    for (uint8_t k = 0; k < d.count(); ++k) dtcKept |= d.at(k).kind == KIND_DTC;
    CHECK(d.count() == 10 && dtcKept, "nothing read: inactive items dropped before an active DTC");

    printf("-- persistence\n");
    uint8_t blob[2000];
    size_t n = s.serialize(blob, sizeof blob);
    Store r;
    CHECK(n > 6 && r.deserialize(blob, n) && r.count() == s.count() && r.unread() == s.unread() &&
          memcmp(&r.at(0), &s.at(0), sizeof(Item)) == 0, "serialize -> deserialize identical");
    r.addOta(1, true, v, "z", 1);
    CHECK(r.at(0).id > s.at(0).id, "ids keep increasing after reload");
    CHECK(s.serialize(blob, 10) == 0, "buffer too small -> 0");
    blob[2] = 9;
    CHECK(!r.deserialize(blob, n), "wrong version rejected");
    CHECK(!r.deserialize(blob, 3) && !r.deserialize(nullptr, 0), "short blob rejected");
    CHECK(Store::blobSize() >= 6 + 10 * sizeof(Item) && sizeof(Item) <= 120, "blob size <= 1.2 KB (NVS)");
    CHECK(s.remove(s.at(0).id) && !s.remove(0xFFF0), "remove by id");
    printf("-- phase 9: update offers / OTA results\n");
    {
        Store u;
        const uint8_t v101[3] = { 1, 0, 1 }, v102[3] = { 1, 0, 2 }, run100[3] = { 1, 0, 0 };
        CHECK(u.setUpdate(1, v101, run100, DEC_PENDING, DL_NONE, "", 100) && u.count() == 1 && u.unread() == 1,
              "offer MCU1 1.0.1 -> 1 unread item");
        const Item &a = u.at(0);
        CHECK(a.kind == KIND_UPDATE && a.active == 1 && a.ver[2] == 1 && a.ff[2] == 0 && a.value == DEC_PENDING, "fields: offered / running version, pending");
        uint16_t id = a.id;
        u.markRead(id);
        CHECK(!u.setUpdate(1, v101, run100, DEC_PENDING, DL_NONE, "", 200), "same offer again -> no change");
        CHECK(u.setUpdate(1, v101, run100, DEC_ACCEPTED, DL_DOWNLOADING, "", 200) && u.at(0).id == id && u.unread() == 0,
              "accepted / downloading -> updated in place, stays read");
        CHECK(u.setUpdate(1, v102, run100, DEC_PENDING, DL_NONE, "", 300) && u.count() == 1 && u.at(0).id != id && u.unread() == 1,
              "newer version 1.0.2 -> replaces the old offer, unread");
        CHECK(u.setUpdate(3, v101, run100, DEC_PENDING, DL_NONE, "", 300) && u.count() == 2 && u.findUpdate(1) == 1, "one offer per ECU");
        CHECK(u.removeUpdate(1) && u.findUpdate(1) < 0 && u.count() == 1, "removeUpdate");
        CHECK(u.addOtaResult(3, OTA_RESTORED, run100, "restored", 400) && u.at(0).kind == KIND_OTA && u.at(0).value == OTA_RESTORED,
              "OTA result code RESTORED stored");
        uint8_t blob[NOTIF_BLOB_SIZE];
        size_t n = u.serialize(blob, sizeof blob);
        Store w;
        CHECK(w.deserialize(blob, n) && w.count() == 2 && w.at(1).kind == KIND_UPDATE && w.at(0).value == OTA_RESTORED,
              "update offers survive the NVS blob");
        for (int k = 0; k < 12; ++k) w.addOta(2, true, run100, "x", 500 + k);
        CHECK(w.findUpdate(3) >= 0, "full list: active (pending) offer kept, inactive OTA items evicted first");
    }

    printf("NOTIFICATION-LOGIC: %d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
