#include "Notification_Logic.h"
#include <string.h>

namespace Notif {

static const uint8_t TF = 0x01;   /* UDS testFailed */

void Store::clear()
{
    memset(items_, 0, sizeof(items_));
    count_ = 0;
    nextId_ = 1;
    revision_ = 0;
}

uint8_t Store::unread() const
{
    uint8_t n = 0;
    for (uint8_t i = 0; i < count_; ++i) if (!items_[i].read) ++n;
    return n;
}

int Store::find(uint8_t kind, uint8_t ecu, uint32_t dtc) const
{
    for (uint8_t i = 0; i < count_; ++i)
        if (items_[i].kind == kind && items_[i].ecu == ecu && items_[i].dtc == dtc) return i;
    return -1;
}

void Store::moveTop(int idx)
{
    if (idx <= 0) return;
    Item t = items_[idx];
    memmove(&items_[1], &items_[0], sizeof(Item) * size_t(idx));
    items_[0] = t;
}

void Store::removeAt(int idx)
{
    if (idx < 0 || idx >= count_) return;
    memmove(&items_[idx], &items_[idx + 1], sizeof(Item) * size_t(count_ - idx - 1));
    --count_;
    memset(&items_[count_], 0, sizeof(Item));
}

Item* Store::insertTop()
{
    if (count_ >= NOTIF_MAX) {
        int victim = -1;
        for (int i = count_ - 1; i >= 0 && victim < 0; --i) if (items_[i].read && !items_[i].active) victim = i;
        for (int i = count_ - 1; i >= 0 && victim < 0; --i) if (items_[i].read) victim = i;
        for (int i = count_ - 1; i >= 0 && victim < 0; --i) if (!items_[i].active) victim = i;
        if (victim < 0) victim = count_ - 1;
        removeAt(victim);
    }
    memmove(&items_[1], &items_[0], sizeof(Item) * count_);
    ++count_;
    Item& it = items_[0];
    memset(&it, 0, sizeof(Item));
    it.id = nextId_;
    nextId_ = uint16_t(nextId_ == 0xFFFF ? 1 : nextId_ + 1);
    it.pos = NOTIF_POS_NONE;
    it.time = NOTIF_TS_NONE;
    it.firstTs = it.lastTs = NOTIF_TS_NONE;
    return &it;
}

bool Store::syncEcuDtcs(uint8_t ecu, const DtcInfo* list, uint8_t n, uint32_t now)
{
    bool changed = false;
    /* 1. DTC items of this ECU that the ECU no longer reports -> removed (cleared by a tester) */
    for (int i = count_ - 1; i >= 0; --i) {
        if (items_[i].kind != KIND_DTC || items_[i].ecu != ecu) continue;
        bool still = false;
        for (uint8_t k = 0; k < n; ++k) if (list[k].dtc == items_[i].dtc) still = true;
        if (!still) { removeAt(i); changed = true; }
    }
    /* 2. upsert (oldest first so that the newest event ends on top) */
    for (int k = int(n) - 1; k >= 0; --k) {
        const DtcInfo& d = list[k];
        const bool failing = (d.status & TF) != 0;
        const uint32_t evTime = (d.lastTs != NOTIF_TS_NONE) ? d.lastTs : now;
        int idx = find(KIND_DTC, ecu, d.dtc);
        Item* it;
        if (idx < 0) {
            it = insertTop();
            it->kind = KIND_DTC; it->ecu = ecu; it->dtc = d.dtc;
            it->read = 0; it->time = evTime;
            changed = true;
        } else {
            it = &items_[idx];
            const bool newEvent = (d.occurrence > it->occurrence) || (failing && !it->active);
            if (newEvent) {
                moveTop(idx); it = &items_[0];
                it->read = 0; it->time = evTime;
                changed = true;
            }
        }
        if (it->status != d.status || it->occurrence != d.occurrence || it->active != (failing ? 1 : 0) ||
            it->firstTs != d.firstTs || it->lastTs != d.lastTs || it->pos != d.pos ||
            it->ffValid != (d.ffValid ? 1 : 0) || memcmp(it->ff, d.ff, NOTIF_FF_SIZE) != 0) changed = true;
        it->status = d.status;
        it->occurrence = d.occurrence;
        it->active = failing ? 1 : 0;
        it->firstTs = d.firstTs;
        it->lastTs = d.lastTs;
        it->pos = d.pos;
        it->ffValid = d.ffValid ? 1 : 0;
        memcpy(it->ff, d.ff, NOTIF_FF_SIZE);
    }
    if (changed) touch();
    return changed;
}

bool Store::removeDtcsOfEcu(uint8_t ecu)
{
    bool changed = false;
    for (int i = count_ - 1; i >= 0; --i)
        if (items_[i].kind == KIND_DTC && items_[i].ecu == ecu) { removeAt(i); changed = true; }
    if (changed) touch();
    return changed;
}

bool Store::batteryLow(uint8_t percent, uint32_t now)
{
    int idx = find(KIND_BATTERY, 0, 0);
    if (idx >= 0 && items_[idx].active) {
        if (items_[idx].value == percent) return false;
        items_[idx].value = percent;                 /* same episode: just the value */
        touch();
        return true;
    }
    Item* it;
    if (idx >= 0) { moveTop(idx); it = &items_[0]; }
    else { it = insertTop(); it->kind = KIND_BATTERY; }
    it->active = 1; it->read = 0; it->value = percent; it->time = now;
    touch();
    return true;
}

bool Store::batteryOk()
{
    int idx = find(KIND_BATTERY, 0, 0);
    if (idx < 0 || !items_[idx].active) return false;
    items_[idx].active = 0;
    touch();
    return true;
}

bool Store::ecuLost(uint8_t ecu, uint32_t now)
{
    int idx = find(KIND_ECU, ecu, 0);
    if (idx >= 0 && items_[idx].active) return false;
    Item* it;
    if (idx >= 0) { moveTop(idx); it = &items_[0]; }
    else { it = insertTop(); it->kind = KIND_ECU; it->ecu = ecu; }
    it->active = 1; it->read = 0; it->time = now;
    touch();
    return true;
}

bool Store::ecuBack(uint8_t ecu)
{
    int idx = find(KIND_ECU, ecu, 0);
    if (idx < 0 || !items_[idx].active) return false;
    items_[idx].active = 0;
    touch();
    return true;
}

bool Store::addOta(uint8_t ecu, bool success, const uint8_t ver[3], const char* msg, uint32_t now)
{
    Item* it = insertTop();
    it->kind = KIND_OTA; it->ecu = ecu; it->value = success ? 1 : 0;
    it->ver[0] = ver[0]; it->ver[1] = ver[1]; it->ver[2] = ver[2];
    it->time = now; it->read = 0;
    if (msg) { strncpy(it->msg, msg, NOTIF_MSG_LEN - 1); it->msg[NOTIF_MSG_LEN - 1] = 0; }
    touch();
    return true;
}

bool Store::addOtaResult(uint8_t ecu, uint8_t code, const uint8_t ver[3], const char* msg, uint32_t now)
{
    bool r = addOta(ecu, code == OTA_UPDATED, ver, msg, now);
    items_[0].value = code;
    return r;
}

bool Store::setUpdate(uint8_t ecu, const uint8_t ver[3], const uint8_t running[3], uint8_t decision, uint8_t dl,
                      const char* msg, uint32_t now)
{
    int i = find(KIND_UPDATE, ecu, 0);
    if (i >= 0 && memcmp(items_[i].ver, ver, 3) == 0) {
        Item& it = items_[i];
        char m[NOTIF_MSG_LEN]; memset(m, 0, sizeof(m));
        if (msg) strncpy(m, msg, NOTIF_MSG_LEN - 1);
        if (it.value == decision && it.status == dl && strcmp(it.msg, m) == 0) return false;
        it.value = decision; it.status = dl;
        memcpy(it.msg, m, NOTIF_MSG_LEN);
        touch();
        return true;
    }
    if (i >= 0) removeAt(i);                          /* other version offered: replace */
    Item* it = insertTop();
    it->kind = KIND_UPDATE; it->ecu = ecu; it->read = 0; it->active = 1;
    memcpy(it->ver, ver, 3);
    memcpy(it->ff, running, 3);
    it->value = decision; it->status = dl; it->time = now;
    if (msg) { strncpy(it->msg, msg, NOTIF_MSG_LEN - 1); it->msg[NOTIF_MSG_LEN - 1] = 0; }
    touch();
    return true;
}

bool Store::removeUpdate(uint8_t ecu)
{
    int i = find(KIND_UPDATE, ecu, 0);
    if (i < 0) return false;
    removeAt(i);
    touch();
    return true;
}

bool Store::markRead(uint16_t id)
{
    for (uint8_t i = 0; i < count_; ++i)
        if (items_[i].id == id) {
            if (items_[i].read) return false;
            items_[i].read = 1; touch(); return true;
        }
    return false;
}

bool Store::markAllRead()
{
    bool changed = false;
    for (uint8_t i = 0; i < count_; ++i) if (!items_[i].read) { items_[i].read = 1; changed = true; }
    if (changed) touch();
    return changed;
}

bool Store::remove(uint16_t id)
{
    for (uint8_t i = 0; i < count_; ++i)
        if (items_[i].id == id) { removeAt(i); touch(); return true; }
    return false;
}

size_t Store::serialize(uint8_t* buf, size_t max) const
{
    size_t n = 6u + size_t(count_) * sizeof(Item);
    if (max < n) return 0;
    buf[0] = 'N'; buf[1] = 'T'; buf[2] = 1; buf[3] = count_;
    buf[4] = uint8_t(nextId_); buf[5] = uint8_t(nextId_ >> 8);
    memcpy(&buf[6], items_, size_t(count_) * sizeof(Item));
    return n;
}

bool Store::deserialize(const uint8_t* buf, size_t len)
{
    if (len < 6 || buf[0] != 'N' || buf[1] != 'T' || buf[2] != 1 || buf[3] > NOTIF_MAX) return false;
    if (len != 6u + size_t(buf[3]) * sizeof(Item)) return false;
    clear();
    count_ = buf[3];
    nextId_ = uint16_t(buf[4] | (buf[5] << 8));
    if (nextId_ == 0) nextId_ = 1;
    memcpy(items_, &buf[6], size_t(count_) * sizeof(Item));
    for (uint8_t i = 0; i < count_; ++i) {
        items_[i].msg[NOTIF_MSG_LEN - 1] = 0;
        if (items_[i].kind < KIND_DTC || items_[i].kind > KIND_UPDATE) { clear(); return false; }
    }
    return true;
}

} // namespace Notif
