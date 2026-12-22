/**
 * @file    VehicleLogic.h
 * @brief   Display rules of the vehicle data (plain C++11, no Qt) -> unit tested on the PC
 *          (APP_QT/tests/core). Used by VehicleDataController.
 */
#ifndef VEHICLELOGIC_H
#define VEHICLELOGIC_H

namespace VehicleLogic {

/* ---- battery (3S Li-ion, % computed by the ESP32) ---- */
enum BatteryColor { BatteryWhite = 0, BatteryRed, BatteryGreen, BatteryUnknown };
const int BATTERY_LOW_PERCENT  = 20;   /* < 20 %: red + "Pin yếu"     */
const int BATTERY_FULL_PERCENT = 90;   /* > 90 %: green                */
BatteryColor batteryColor(bool valid, int percent, bool charging);
bool         batteryLow(bool valid, int percent, bool charging);

/* ---- tires (BMP280 kPa, thresholds editable in Settings) ---- */
enum TireLevel { TireUnknown = 0, TireRed, TireYellow, TireGood };
const double TIRE_RED_DEFAULT    = 95.0;
const double TIRE_YELLOW_DEFAULT = 99.0;
const double TIRE_KPA_MIN        = 30.0;
const double TIRE_KPA_MAX        = 120.0;
TireLevel tireLevel(bool online, bool valid, double kPa, double redBelow, double yellowBelow);
/** Clamp to [MIN, MAX] and keep red < yellow (yellow = red + 1 if needed). */
void      sanitizeThresholds(double& redBelow, double& yellowBelow);

/* ---- mirrors: priority warning (blink) > lock/unlock (2 blinks) > IR obstacle (steady) ---- */
bool mirrorLit(bool irObstacle, bool lockBlinkRunning, bool warningBlinking, bool blinkPhaseOn);

} // namespace VehicleLogic

#endif
