#ifndef COSIM_COMMON_H
#define COSIM_COMMON_H
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include "DiagTester_OtaImage.h"
extern int t_pass, t_fail;
#define CHECK(cond, msg) do { if (cond) { t_pass++; printf("  [PASS] %s\n", msg); } \
                              else { t_fail++; printf("  [FAIL] %s  (%s:%d)\n", msg, __FILE__, __LINE__); } } while (0)
static inline std::vector<uint8_t> loadFile(const char *p)
{
    FILE *f = fopen(p, "rb");
    if (!f) { printf("cannot open %s\n", p); exit(2); }
    std::vector<uint8_t> v; int c;
    while ((c = fgetc(f)) != EOF) v.push_back(uint8_t(c));
    fclose(f);
    return v;
}
class MemSource : public DiagTester::IOtaSource {
public:
    MemSource(const uint8_t *d, uint32_t n) : d_(d), n_(n), failAt_(0xFFFFFFFFu) {}
    uint32_t size() override { return n_; }
    bool read(uint32_t off, uint8_t *b, uint32_t len) override {
        if (off + len > n_ || off >= failAt_) return false;
        for (uint32_t i = 0; i < len; ++i) b[i] = d_[off + i];
        return true;
    }
    void failFrom(uint32_t off) { failAt_ = off; }
private:
    const uint8_t *d_; uint32_t n_; uint32_t failAt_;
};
#endif
