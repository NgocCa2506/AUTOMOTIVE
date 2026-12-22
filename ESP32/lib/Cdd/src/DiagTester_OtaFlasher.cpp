#include "DiagTester_OtaFlasher.h"
#include <string.h>

namespace DiagTester {

const char* otaStageName(OtaStage s)
{
    static const char* const names[] = { "idle", "checking", "enter_boot", "erasing", "writing",
                                         "verifying", "rebooting", "complete", "failed" };
    return (unsigned)s < sizeof(names) / sizeof(names[0]) ? names[s] : "?";
}

int OtaFlasher::req(const uint8_t* q, uint16_t n, uint32_t p2)
{
    int r = uds_.request(q, n, rsp_, sizeof(rsp_), p2);
    if (Uds::isNegative(rsp_, r)) lastNrc_ = rsp_[2];
    return r;
}

bool OtaFlasher::expect(int n, uint8_t sid, uint16_t minLen)
{
    return n >= int(minLen) && rsp_[0] == uint8_t(sid + 0x40);
}

OtaResult OtaFlasher::fail(OtaStage st, const char* msg)
{
    OtaResult r = { false, st, lastNrc_, msg };
    return r;
}

bool OtaFlasher::forceBoot()
{
    static const uint8_t qProg[] = { 0x10, 0x02 };
    if (power_ == 0 || !power_->powerCycle()) return false;
    uint32_t start = link_.nowMs();
    while (uint32_t(link_.nowMs() - start) < FORCE_BOOT_MS) {
        if (expect(req(qProg, sizeof(qProg), 15), 0x10)) {
            link_.sleepMs(20);                 /* drop the extra 50 02 answers */
            link_.flush();
            return true;
        }
    }
    return false;
}

OtaResult OtaFlasher::run(IOtaSource& src, const OtaHeader& hdr, IOtaProgress& prog)
{
    static const uint8_t qMode[]  = { 0x22, 0xF1, 0xA0 };
    static const uint8_t qExt[]   = { 0x10, 0x03 };
    static const uint8_t qProg[]  = { 0x10, 0x02 };
    static const uint8_t qErase[] = { 0x31, 0x01, 0xFF, 0x00 };
    static const uint8_t qExit[]  = { 0x37 };
    static const uint8_t qCheck[] = { 0x31, 0x01, 0xFF, 0x01 };
    static const uint8_t qReset[] = { 0x11, 0x01 };
    static const uint8_t qVer[]   = { 0x22, 0xF1, 0x89 };
    const uint32_t total = OTA_HEADER_SIZE + hdr.appSize;
    uint8_t blk[BLOCK_DATA + 2];
    int n;

    lastNrc_ = 0;
    uds_.setEcu(hdr.ecuId);

    prog.onStage(OTA_ST_ENTER_BOOT, "Entering bootloader");
    n = req(qMode, sizeof(qMode));
    if (!expect(n, 0x22, 5)) {
        /* hung App / no answer: catch the bootloader window after a power-cycle (phase 9) */
        if (!forceBoot()) return fail(OTA_ST_ENTER_BOOT, "ECU does not answer (22 F1A0)");
    } else if (rsp_[4] == 0u) {
        if (!expect(req(qExt, sizeof(qExt)), 0x10)) return fail(OTA_ST_ENTER_BOOT, "10 03 rejected");
        if (!expect(req(qProg, sizeof(qProg)), 0x10)) return fail(OTA_ST_ENTER_BOOT, "10 02 rejected by the App");
        link_.sleepMs(BOOT_WAIT_MS);
        n = req(qMode, sizeof(qMode));
        if (!expect(n, 0x22, 5) || rsp_[4] != 1u) return fail(OTA_ST_ENTER_BOOT, "ECU did not start the bootloader");
    } else {
        if (!expect(req(qProg, sizeof(qProg)), 0x10)) return fail(OTA_ST_ENTER_BOOT, "10 02 rejected by the bootloader");
    }

    prog.onStage(OTA_ST_ERASING, "Erasing application flash");
    n = req(qErase, sizeof(qErase));
    if (!expect(n, 0x31, 5) || rsp_[4] != 0u) return fail(OTA_ST_ERASING, "Erase failed (31 FF00)");

    {
        uint8_t q[11] = { 0x34, 0x00, 0x44 };
        putU32BE(&q[3], OTA_DL_ADDR);
        putU32BE(&q[7], total);
        n = req(q, sizeof(q));
        if (!expect(n, 0x34, 4)) return fail(OTA_ST_WRITING, "Request download rejected (34)");
        if (rsp_[1] != 0x20 || getU16BE(&rsp_[2]) < BLOCK_DATA + 2) return fail(OTA_ST_WRITING, "Unexpected max block length");
    }

    prog.onStage(OTA_ST_WRITING, "Transferring firmware");
    uint32_t off = 0;
    uint8_t  bsc = 1;
    while (off < total) {
        uint32_t len = total - off;
        if (len > BLOCK_DATA) len = BLOCK_DATA;
        blk[0] = 0x36;
        blk[1] = bsc;
        if (!src.read(off, &blk[2], len)) return fail(OTA_ST_WRITING, "Cannot read the OTA file");
        bool ok = false;
        for (uint8_t a = 0; a <= BLOCK_RETRIES && !ok; ++a) {
            n = req(blk, uint16_t(len + 2));
            if (expect(n, 0x36, 2) && rsp_[1] == bsc) { ok = true; }
            else if (n >= 0) { break; }                    /* negative response: no repeat */
        }
        if (!ok) return fail(OTA_ST_WRITING, "Transfer data failed (36)");
        off += len;
        bsc = uint8_t(bsc + 1);
        prog.onBytes(off, total);
    }
    if (!expect(req(qExit, sizeof(qExit)), 0x37)) return fail(OTA_ST_WRITING, "Transfer exit rejected (37)");

    prog.onStage(OTA_ST_VERIFYING, "ECU verifying CRC32");
    n = req(qCheck, sizeof(qCheck));
    if (!expect(n, 0x31, 5)) return fail(OTA_ST_VERIFYING, "Check routine failed (31 FF01)");
    if (rsp_[4] != 0u) return fail(OTA_ST_VERIFYING, "ECU rejected the image (CRC / ECU ID)");

    prog.onStage(OTA_ST_REBOOTING, "Starting new application");
    if (!expect(req(qReset, sizeof(qReset)), 0x11)) return fail(OTA_ST_REBOOTING, "ECU reset rejected (11 01)");
    link_.sleepMs(APP_WAIT_MS);
    n = req(qMode, sizeof(qMode));
    if (!expect(n, 0x22, 5) || rsp_[4] != 0u) return fail(OTA_ST_REBOOTING, "New application did not start");
    n = req(qVer, sizeof(qVer));
    if (!expect(n, 0x22, 6) || rsp_[3] != hdr.verMajor || rsp_[4] != hdr.verMinor || rsp_[5] != hdr.verPatch) {
        return fail(OTA_ST_REBOOTING, "Version after update does not match");
    }
    prog.onStage(OTA_ST_DONE, "Update complete");
    OtaResult r = { true, OTA_ST_DONE, 0, "Update complete" };
    return r;
}

} // namespace DiagTester
