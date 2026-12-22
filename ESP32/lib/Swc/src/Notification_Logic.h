/**
 * @file    Notification_Logic.h
 * @brief   Portable notification list of the gateway (plain C++11, no Arduino) -> unit tested on the PC
 *          (ESP32/test/host) and in the co-simulation. Phase 8.
 *
 *  - max NOTIF_MAX (10) items, newest first, persisted as one binary blob (serialize / deserialize)
 *  - kinds: DTC (one item per ECU + DTC, updated in place), battery low (one item), ECU lost (one per ECU),
 *    OTA result (always a new item); phase 9 adds the OTA offer kinds
 *  - read / unread; a new event (new DTC, new occurrence, DTC failing again, battery low again,
 *    ECU lost again) moves the item to the top and makes it unread
 *  - full list: drop the oldest item that is read and no longer active, else oldest read,
 *    else oldest inactive, else the oldest
 */
#ifndef NOTIFICATION_LOGIC_H
#define NOTIFICATION_LOGIC_H

#include <stdint.h>
#include <stddef.h>

namespace Notif {

static const uint8_t  NOTIF_MAX       = 10;
static const uint8_t  NOTIF_FF_SIZE   = 12;
static const uint8_t  NOTIF_MSG_LEN   = 48;
static const uint32_t NOTIF_TS_NONE   = 0xFFFFFFFFu;   /* "unknown time" */
static const uint8_t  NOTIF_POS_NONE  = 0xFF;

enum Kind { KIND_NONE = 0, KIND_DTC = 1, KIND_BATTERY = 2, KIND_OTA = 3, KIND_ECU = 4, KIND_UPDATE = 5 };

/* phase 9: KIND_UPDATE (offer of a new version, one per ECU)
 *   ver = offered version, ff[0..2] = version running when offered,
 *   value = Decision, status = DlState, active = 1 until installed / withdrawn */
enum Decision { DEC_PENDING = 0, DEC_ACCEPTED = 1, DEC_REJECTED = 2 };
enum DlState  { DL_NONE = 0, DL_DOWNLOADING = 1, DL_READY = 2, DL_ERROR = 3 };
/* phase 9: KIND_OTA value = OtaCode */
enum OtaCode  { OTA_FAILED_KEPT = 0, OTA_UPDATED = 1, OTA_RESTORED = 2, OTA_SERVICE = 3 };

struct Item {
    uint16_t id;          /* unique, increasing (survives reboots)               */
    uint8_t  kind;
    uint8_t  ecu;         /* 1..3, 0 = none                                      */
    uint8_t  read;        /* 0 / 1                                               */
    uint8_t  active;      /* DTC testFailed / battery still low / ECU still lost */
    uint8_t  status;      /* DTC: UDS status byte                                */
    uint8_t  occurrence;  /* DTC                                                 */
    uint8_t  pos;         /* DTC: tire 0..3 (FL FR RL RR), NOTIF_POS_NONE        */
    uint8_t  value;       /* battery: percent; OTA: 1 success / 0 failed         */
    uint8_t  ver[3];      /* OTA version                                         */
    uint8_t  ffValid;     /* DTC freeze frame valid                              */
    uint32_t dtc;         /* DTC 3 bytes                                         */
    uint32_t time;        /* unix time of the last event, NOTIF_TS_NONE unknown  */
    uint32_t firstTs;     /* DTC first / last failure time from the ECU          */
    uint32_t lastTs;
    uint8_t  ff[NOTIF_FF_SIZE];
    char     msg[NOTIF_MSG_LEN];
};

/* NVS blob: 6 byte header + items */
static const size_t NOTIF_BLOB_SIZE = 6u + NOTIF_MAX * sizeof(Item);

struct DtcInfo {          /* one DTC as read from the ECU (UDS 19 02/06/04) */
    uint32_t dtc;
    uint8_t  status;
    uint8_t  occurrence;
    uint32_t firstTs, lastTs;
    bool     ffValid;
    uint8_t  ff[NOTIF_FF_SIZE];
    uint8_t  pos;
};

class Store {
public:
    Store() { clear(); }
    void clear();

    uint8_t     count() const { return count_; }
    const Item& at(uint8_t i) const { return items_[i]; }
    uint8_t     unread() const;
    uint32_t    revision() const { return revision_; }   /* +1 at every change */

    /** Replace all DTC items of 'ecu' by the ECU DTC memory (n = 0: ECU has no DTC). Returns true if changed. */
    bool syncEcuDtcs(uint8_t ecu, const DtcInfo* list, uint8_t n, uint32_t now);
    bool removeDtcsOfEcu(uint8_t ecu);
    bool batteryLow(uint8_t percent, uint32_t now);      /* low episode starts (or continues) */
    bool batteryOk();                                    /* episode over                      */
    bool ecuLost(uint8_t ecu, uint32_t now);
    bool ecuBack(uint8_t ecu);
    bool addOta(uint8_t ecu, bool success, const uint8_t ver[3], const char* msg, uint32_t now);
    bool addOtaResult(uint8_t ecu, uint8_t code, const uint8_t ver[3], const char* msg, uint32_t now);

    /** phase 9: offer of 'ver' for 'ecu'. A different version -> new unread item at the top;
     *  same version -> decision / download state updated in place. Returns true if changed. */
    bool setUpdate(uint8_t ecu, const uint8_t ver[3], const uint8_t running[3], uint8_t decision, uint8_t dl,
                   const char* msg, uint32_t now);
    bool removeUpdate(uint8_t ecu);
    int  findUpdate(uint8_t ecu) const { return find(KIND_UPDATE, ecu, 0); }

    bool markRead(uint16_t id);
    bool markAllRead();
    bool remove(uint16_t id);

    /** Binary blob for NVS: [magic 'N','T', version 1, count, nextId lo, hi][count x Item] */
    size_t serialize(uint8_t* buf, size_t max) const;
    bool   deserialize(const uint8_t* buf, size_t len);
    static size_t blobSize() { return NOTIF_BLOB_SIZE; }

private:
    int   find(uint8_t kind, uint8_t ecu, uint32_t dtc) const;
    Item* insertTop();                 /* new item at index 0 (evicts if full), id assigned */
    void  moveTop(int idx);
    void  removeAt(int idx);
    void  touch() { ++revision_; }

    Item     items_[NOTIF_MAX];
    uint8_t  count_;
    uint16_t nextId_;
    uint32_t revision_;
};

} // namespace Notif

#endif
