#include "VehicleData_Logic.h"

namespace VehicleData {

/* per-cell rest voltage (mV) -> percent, descending */
static const uint16_t kCurveMv[] = { 4200, 4150, 4110, 4080, 4020, 3980, 3950, 3910, 3870, 3850, 3840,
                                     3820, 3800, 3790, 3770, 3750, 3730, 3710, 3690, 3610, 3300, 3000 };
static const uint8_t  kCurvePc[] = {  100,   95,   90,   85,   80,   75,   70,   65,   60,   55,   50,
                                       45,   40,   35,   30,   25,   20,   15,   10,    5,    2,    0 };
static const unsigned kCurveN = sizeof(kCurveMv) / sizeof(kCurveMv[0]);

uint8_t batteryPercent(uint32_t packMv, uint8_t cells)
{
    if (cells == 0) return 0;
    uint32_t cell = packMv / cells;
    if (cell >= kCurveMv[0]) return 100;
    if (cell <= kCurveMv[kCurveN - 1]) return 0;
    for (unsigned i = 1; i < kCurveN; ++i) {
        if (cell >= kCurveMv[i]) {
            uint32_t hiMv = kCurveMv[i - 1], loMv = kCurveMv[i];
            uint32_t hiPc = kCurvePc[i - 1], loPc = kCurvePc[i];
            /* rounded linear interpolation */
            return uint8_t(loPc + ((cell - loMv) * (hiPc - loPc) + (hiMv - loMv) / 2) / (hiMv - loMv));
        }
    }
    return 0;
}

BatteryMonitor::BatteryMonitor(const BatteryConfig& cfg) : cfg_(cfg) { reset(); }

void BatteryMonitor::reset()
{
    st_.valid = false; st_.percent = 0; st_.mv = 0; st_.ma = 0; st_.charging = false;
    filtMv_x16_ = 0; havePrev_ = false;
    below_ = false; belowSince_ = 0; above_ = false; aboveSince_ = 0;
}

void BatteryMonitor::update(uint32_t nowMs, bool valid, uint16_t mv, int16_t ma)
{
    if (!valid) { reset(); return; }
    /* voltage EMA (alpha 1/4): removes load ripple without hiding a real change for long */
    if (!havePrev_) { filtMv_x16_ = uint32_t(mv) * 16u; havePrev_ = true; }
    else            { filtMv_x16_ = filtMv_x16_ + (int32_t(mv) * 16 - int32_t(filtMv_x16_)) / 4; }
    st_.valid = true;
    st_.mv = uint16_t((filtMv_x16_ + 8u) / 16u);
    st_.ma = ma;
    st_.percent = batteryPercent(st_.mv, cfg_.cells);

    /* charging = current flowing INTO the battery for confirmMs; released after releaseMs */
    bool into = ma <= cfg_.chargeMa;
    if (into) {
        above_ = false;
        if (!below_) { below_ = true; belowSince_ = nowMs; }
        if (!st_.charging && uint32_t(nowMs - belowSince_) >= cfg_.confirmMs) st_.charging = true;
    } else {
        below_ = false;
        if (!above_) { above_ = true; aboveSince_ = nowMs; }
        if (st_.charging && uint32_t(nowMs - aboveSince_) >= cfg_.releaseMs) st_.charging = false;
    }
}

} // namespace VehicleData
