#include "DiagTester_Backup.h"
#include "DiagTester_Crc32.h"
#include <string.h>

namespace DiagTester {

const char* backupErrorText(BackupError e)
{
    switch (e) {
    case BACKUP_OK:        return "OK";
    case BACKUP_NO_ANSWER: return "ECU does not answer";
    case BACKUP_NOT_APP:   return "ECU is not running its application";
    case BACKUP_SESSION:   return "Extended session rejected";
    case BACKUP_READ:      return "Read memory (0x23) failed";
    case BACKUP_HEADER:    return "App Header in flash invalid";
    case BACKUP_SINK:      return "Cannot store the backup";
    default:               return "Unknown";
    }
}

static int readMem(Uds& uds, uint32_t addr, uint16_t len, uint8_t* out)
{
    uint8_t q[8] = { 0x23, 0x24 };
    uint8_t rsp[BACKUP_BLOCK + 8];
    putU32BE(&q[2], addr);
    q[6] = uint8_t(len >> 8);
    q[7] = uint8_t(len);
    int n = uds.request(q, sizeof(q), rsp, sizeof(rsp));
    if (n != int(len) + 1 || rsp[0] != 0x63) return -1;
    memcpy(out, &rsp[1], len);
    return 0;
}

BackupError readFirmware(Uds& uds, uint8_t ecu, IBackupSink& sink, OtaHeader& hdr,
                         void (*progress)(uint32_t, uint32_t))
{
    static const uint8_t qMode[] = { 0x22, 0xF1, 0xA0 };
    static const uint8_t qExt[]  = { 0x10, 0x03 };
    static const uint8_t qDef[]  = { 0x10, 0x01 };
    uint8_t rsp[16];
    uint8_t h[32];
    BackupError err = BACKUP_OK;

    uds.setEcu(ecu);
    int n = uds.request(qMode, sizeof(qMode), rsp, sizeof(rsp));
    if (n < 5 || rsp[0] != 0x62) return BACKUP_NO_ANSWER;
    if (rsp[4] != 0u) return BACKUP_NOT_APP;
    n = uds.request(qExt, sizeof(qExt), rsp, sizeof(rsp));
    if (n < 2 || rsp[0] != 0x50) return BACKUP_SESSION;

    do {
        if (readMem(uds, OTA_DL_ADDR, sizeof(h), h) != 0) { err = BACKUP_READ; break; }
        if (getU32LE(&h[0]) != OTA_HDR_MAGIC || crc32Update(0, h, 28) != getU32LE(&h[28]) || h[6] != ecu) {
            err = BACKUP_HEADER; break;
        }
        uint32_t appSize = getU32LE(&h[16]);
        if (appSize < 8u || appSize > OTA_APP_MAX_SIZE) { err = BACKUP_HEADER; break; }
        uint32_t total = OTA_HEADER_SIZE + appSize;
        if (!sink.begin(total)) { err = BACKUP_SINK; break; }
        uint8_t blk[BACKUP_BLOCK];
        for (uint32_t off = 0; off < total && err == BACKUP_OK; off += BACKUP_BLOCK) {
            uint16_t len = uint16_t((total - off) > BACKUP_BLOCK ? BACKUP_BLOCK : (total - off));
            bool ok = false;
            for (int a = 0; a < 3 && !ok; ++a) ok = readMem(uds, OTA_DL_ADDR + off, len, blk) == 0;
            if (!ok) { err = BACKUP_READ; break; }
            if (!sink.write(off, blk, len)) { err = BACKUP_SINK; break; }
            if (progress) progress(off + len, total);
        }
        if (err == BACKUP_OK) {
            hdr.ecuId = h[6];
            uint32_t v = getU32LE(&h[8]);
            hdr.verMajor = uint8_t(v >> 16); hdr.verMinor = uint8_t(v >> 8); hdr.verPatch = uint8_t(v);
            hdr.appSize = appSize; hdr.appCrc32 = getU32LE(&h[20]); hdr.buildTime = getU32LE(&h[24]);
        }
    } while (false);

    (void)uds.request(qDef, sizeof(qDef), rsp, sizeof(rsp));    /* back to default session */
    return err;
}

} // namespace DiagTester
