#include "FirmwareStore.h"
#include <SPIFFS.h>

namespace {
class SpiffsSource : public DiagTester::IOtaSource {
public:
    File f;
    uint32_t size() override { return f.size(); }
    bool read(uint32_t off, uint8_t* b, uint32_t len) override {
        if (f.position() != off && !f.seek(off)) return false;
        return f.read(b, len) == len;
    }
};
SpiffsSource fs_src;
bool fs_open = false;
}

bool FirmwareStore_Exists(const char* path) { return SPIFFS.exists(path); }

DiagTester::IOtaSource* FirmwareStore_Open(const char* path)
{
    if (fs_open) return nullptr;
    fs_src.f = SPIFFS.open(path, "r");
    if (!fs_src.f) return nullptr;
    fs_open = true;
    return &fs_src;
}

void FirmwareStore_Close(void)
{
    if (fs_open) { fs_src.f.close(); fs_open = false; }
}

bool FirmwareStore_Remove(const char* path) { return !SPIFFS.exists(path) || SPIFFS.remove(path); }

bool FirmwareStore_Rename(const char* from, const char* to)
{
    if (!SPIFFS.exists(from)) return false;
    SPIFFS.remove(to);
    return SPIFFS.rename(from, to);
}

namespace {
class SpiffsSink : public DiagTester::IBackupSink {
public:
    File f;
    String path;
    uint32_t written = 0;
    bool begin(uint32_t) override { written = 0; return (bool)f; }
    bool write(uint32_t off, const uint8_t* d, uint32_t n) override {
        if (off != written) return false;                 /* sequential only */
        if (f.write(d, n) != n) return false;
        written += n;
        return true;
    }
};
SpiffsSink fs_sink;
bool fs_writing = false;
}

DiagTester::IBackupSink* FirmwareStore_BeginWrite(const char* path)
{
    if (fs_writing) return nullptr;
    fs_sink.path = path;
    fs_sink.f = SPIFFS.open(String(path) + ".tmp", "w");
    if (!fs_sink.f) return nullptr;
    fs_writing = true;
    return &fs_sink;
}

bool FirmwareStore_EndWrite(bool commit)
{
    if (!fs_writing) return false;
    fs_writing = false;
    fs_sink.f.close();
    String tmp = fs_sink.path + ".tmp";
    if (!commit) { SPIFFS.remove(tmp); return false; }
    SPIFFS.remove(fs_sink.path);
    return SPIFFS.rename(tmp, fs_sink.path);
}
