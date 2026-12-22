/**
 * @file    VehicleData_Logic.h
 * @brief   Portable algorithms of Swc_VehicleData (plain C++11, no Arduino / FreeRTOS)
 *          -> unit tested on the PC (ESP32/test/host) and in the co-simulation.
 *          - 3S Li-ion state of charge from the pack voltage (discharge curve, interpolated)
 *          - voltage filter + charging detection from the INA219 current direction
 */
#ifndef VEHICLEDATA_LOGIC_H
#define VEHICLEDATA_LOGIC_H

#include <stdint.h>

namespace VehicleData {

/** Percent 0..100 of a Li-ion pack of 'cells' cells in series at packMv (typical
 *  rest-voltage curve per cell: 4.20 V = 100 %, 3.73 V = 20 %, 3.00 V = 0 %). */
uint8_t batteryPercent(uint32_t packMv, uint8_t cells);

struct BatteryConfig {
    uint8_t  cells;
    int16_t  chargeMa;          /* current <= chargeMa means "into the battery" (negative) */
    uint32_t confirmMs;         /* charging after this time below chargeMa                 */
    uint32_t releaseMs;         /* not charging after this time above chargeMa             */
};

struct BatteryState {
    bool     valid;             /* INA219 data valid (ECU2 online, sensor OK)              */
    uint8_t  percent;
    uint16_t mv;                /* filtered pack voltage                                   */
    int16_t  ma;                /* last current                                            */
    bool     charging;
};

class BatteryMonitor {
public:
    explicit BatteryMonitor(const BatteryConfig& cfg);
    void reset();
    /** One sample (call periodically, e.g. every 100 ms). */
    void update(uint32_t nowMs, bool valid, uint16_t mv, int16_t ma);
    const BatteryState& state() const { return st_; }
private:
    BatteryConfig cfg_;
    BatteryState  st_;
    uint32_t      filtMv_x16_;   /* EMA of the voltage, x16 fixed point */
    bool          havePrev_;
    uint32_t      belowSince_;
    bool          below_;
    uint32_t      aboveSince_;
    bool          above_;
};

} // namespace VehicleData

#endif
