#include "VehicleLogic.h"

namespace VehicleLogic {

BatteryColor batteryColor(bool valid, int percent, bool charging)
{
    if (!valid) return BatteryUnknown;
    if (charging) return BatteryGreen;
    if (percent < BATTERY_LOW_PERCENT) return BatteryRed;
    if (percent > BATTERY_FULL_PERCENT) return BatteryGreen;
    return BatteryWhite;
}

bool batteryLow(bool valid, int percent, bool charging)
{
    return valid && !charging && percent < BATTERY_LOW_PERCENT;
}

TireLevel tireLevel(bool online, bool valid, double kPa, double redBelow, double yellowBelow)
{
    if (!online || !valid) return TireUnknown;
    if (kPa < redBelow) return TireRed;
    if (kPa < yellowBelow) return TireYellow;
    return TireGood;
}

void sanitizeThresholds(double& redBelow, double& yellowBelow)
{
    if (!(redBelow == redBelow)) redBelow = TIRE_RED_DEFAULT;          /* NaN */
    if (!(yellowBelow == yellowBelow)) yellowBelow = TIRE_YELLOW_DEFAULT;
    if (redBelow < TIRE_KPA_MIN) redBelow = TIRE_KPA_MIN;
    if (redBelow > TIRE_KPA_MAX - 1.0) redBelow = TIRE_KPA_MAX - 1.0;
    if (yellowBelow > TIRE_KPA_MAX) yellowBelow = TIRE_KPA_MAX;
    if (yellowBelow <= redBelow) yellowBelow = redBelow + 1.0;
}

bool mirrorLit(bool irObstacle, bool lockBlinkRunning, bool warningBlinking, bool blinkPhaseOn)
{
    if (warningBlinking || lockBlinkRunning) return blinkPhaseOn;
    return irObstacle;
}

} // namespace VehicleLogic
