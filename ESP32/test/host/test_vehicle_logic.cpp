/* [TEST ONLY] Unit test of lib/Swc/src/VehicleData_Logic (battery % and charging detection). */
#include <cstdio>
#include "VehicleData_Logic.h"
using namespace VehicleData;

static int pass = 0, fail = 0;
#define CHECK(c, m) do { if (c) { ++pass; printf("  [PASS] %s\n", m); } else { ++fail; printf("  [FAIL] %s (line %d)\n", m, __LINE__); } } while (0)

int main()
{
    printf("== ESP32 VehicleData_Logic ==\n");
    CHECK(batteryPercent(12600, 3) == 100 && batteryPercent(13000, 3) == 100, "12.6 V and above = 100 %");
    CHECK(batteryPercent(9000, 3) == 0 && batteryPercent(5000, 3) == 0, "9.0 V and below = 0 %");
    CHECK(batteryPercent(11190, 3) == 20, "3.73 V/cell = 20 %");
    CHECK(batteryPercent(11520, 3) == 50, "3.84 V/cell = 50 %");
    CHECK(batteryPercent(12330, 3) == 90, "4.11 V/cell = 90 %");
    CHECK(batteryPercent(11400, 3) == 40 && batteryPercent(11415, 3) == 41 && batteryPercent(11430, 3) == 43, "11.4 V (3.80 V/cell) = 40 %, 3.805 -> 41 %, 3.81 -> 43 % (interpolated, rounded)");
    bool mono = true;
    for (unsigned mv = 9000; mv < 12700; mv += 10) if (batteryPercent(mv + 10, 3) < batteryPercent(mv, 3)) mono = false;
    CHECK(mono, "percent never decreases when the voltage rises (9.0 .. 12.7 V)");
    CHECK(batteryPercent(4200, 1) == 100 && batteryPercent(8400, 2) == 100 && batteryPercent(100, 0) == 0, "1S / 2S / 0 cells");

    BatteryConfig cfg = { 3, -50, 10000, 3000 };
    BatteryMonitor m(cfg);
    uint32_t t = 0;
    m.update(t, true, 11400, 300);
    CHECK(m.state().valid && m.state().mv == 11400 && !m.state().charging, "first sample: valid, no filter lag");
    for (int i = 0; i < 3; ++i) { t += 100; m.update(t, true, 11000, 300); }
    CHECK(m.state().mv > 11000 && m.state().mv < 11400, "voltage step is filtered (EMA)");
    for (int i = 0; i < 40; ++i) { t += 100; m.update(t, true, 11000, 300); }
    CHECK(m.state().mv >= 10995 && m.state().mv <= 11005, "filter converges after a few seconds");
    for (int i = 0; i < 99; ++i) { t += 100; m.update(t, true, 11000, -200); }
    CHECK(!m.state().charging, "-200 mA for 9.9 s -> not yet charging");
    t += 100; m.update(t, true, 11000, -200); t += 100; m.update(t, true, 11000, -200);
    CHECK(m.state().charging, "-200 mA for 10 s -> charging");
    for (int i = 0; i < 20; ++i) { t += 100; m.update(t, true, 11000, 100); }
    CHECK(m.state().charging, "load 2 s -> still charging (release 3 s)");
    for (int i = 0; i < 15; ++i) { t += 100; m.update(t, true, 11000, 100); }
    CHECK(!m.state().charging, "load > 3 s -> not charging");
    for (int i = 0; i < 60; ++i) { t += 100; m.update(t, true, 11000, (i % 2) ? -200 : 300); }
    CHECK(!m.state().charging, "current toggling around 0 -> never charging");
    for (int i = 0; i < 120; ++i) { t += 100; m.update(t, true, 11000, -40); }
    CHECK(!m.state().charging, "-40 mA (above the -50 mA threshold) -> not charging");
    m.update(t, false, 0, 0);
    CHECK(!m.state().valid && !m.state().charging && m.state().percent == 0, "INA219 invalid -> state reset");
    t = 0xFFFFFF00u; m.reset();
    for (int i = 0; i < 110; ++i) { t += 100; m.update(t, true, 12000, -300); }
    CHECK(m.state().charging, "charging detection across the 32-bit millis() wrap");
    printf("VEHICLE-LOGIC: %d passed, %d failed\n", pass, fail);
    return fail ? 1 : 0;
}
