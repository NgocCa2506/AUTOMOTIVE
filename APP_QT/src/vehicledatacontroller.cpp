#include "vehicledatacontroller.h"
#include "vehiclecontroller.h"
#include "core/VehicleLogic.h"

#include <QJsonArray>

VehicleDataController::VehicleDataController(VehicleController *vehicle, QObject *parent)
    : QObject(parent)
    , m_vehicle(vehicle)
    , m_tireRed(VehicleLogic::TIRE_RED_DEFAULT)
    , m_tireYellow(VehicleLogic::TIRE_YELLOW_DEFAULT)
{
}

bool VehicleDataController::batteryLow() const
{
    return VehicleLogic::batteryLow(batteryValid(), m_battPercent, m_charging);
}

QString VehicleDataController::batteryColor() const
{
    switch (VehicleLogic::batteryColor(batteryValid(), m_battPercent, m_charging)) {
    case VehicleLogic::BatteryRed:   return QStringLiteral("red");
    case VehicleLogic::BatteryGreen: return QStringLiteral("green");
    case VehicleLogic::BatteryWhite: return QStringLiteral("white");
    default:                         return QStringLiteral("unknown");
    }
}

QVariantMap VehicleDataController::tireMap(int index) const
{
    static const char *const pos[4] = { "FL", "FR", "RL", "RR" };
    static const char *const label[4] = { "Front L", "Front R", "Back L", "Back R" };
    QVariantMap m;
    if (index < 0 || index > 3)
        return m;
    const Tire &t = m_tire[index];
    const bool online = m_linked && t.online;
    const bool valid = m_linked && t.valid;
    m.insert(QStringLiteral("pos"), QString::fromLatin1(pos[index]));
    m.insert(QStringLiteral("label"), QString::fromLatin1(label[index]));
    m.insert(QStringLiteral("online"), online);
    m.insert(QStringLiteral("valid"), valid);
    m.insert(QStringLiteral("fault"), m_linked && t.fault);
    m.insert(QStringLiteral("lowDtc"), m_linked && t.lowDtc);
    m.insert(QStringLiteral("blink"), m_linked && (t.fault || t.lowDtc));   // "Lỗi DTC thì nháy"
    m.insert(QStringLiteral("kPa"), t.kPa);
    m.insert(QStringLiteral("tempC"), t.tempC);
    m.insert(QStringLiteral("ecu"), t.ecu);
    m.insert(QStringLiteral("idx"), t.idx);
    QString level;
    switch (VehicleLogic::tireLevel(online, valid, t.kPa, m_tireRed, m_tireYellow)) {
    case VehicleLogic::TireRed:    level = QStringLiteral("red"); break;
    case VehicleLogic::TireYellow: level = QStringLiteral("yellow"); break;
    case VehicleLogic::TireGood:   level = QStringLiteral("good"); break;
    default:                       level = QStringLiteral("unknown"); break;
    }
    m.insert(QStringLiteral("level"), level);
    return m;
}

QVariantList VehicleDataController::tires() const
{
    QVariantList l;
    for (int i = 0; i < 4; ++i)
        l.append(tireMap(i));
    return l;
}

bool VehicleDataController::anyTireFault() const
{
    if (!m_linked)
        return false;
    for (const Tire &t : m_tire)
        if (t.fault || t.lowDtc)
            return true;
    return false;
}

bool VehicleDataController::mirrorLit(bool irObstacle, bool lockBlinkRunning, bool warningBlinking, bool blinkPhaseOn) const
{
    return VehicleLogic::mirrorLit(irObstacle, lockBlinkRunning, warningBlinking, blinkPhaseOn);
}

void VehicleDataController::setTireRedKpa(double kPa) { setThresholds(kPa, m_tireYellow); }
void VehicleDataController::setTireYellowKpa(double kPa) { setThresholds(m_tireRed, kPa); }

void VehicleDataController::setThresholds(double redKpa, double yellowKpa)
{
    VehicleLogic::sanitizeThresholds(redKpa, yellowKpa);
    if (qFuzzyCompare(redKpa, m_tireRed) && qFuzzyCompare(yellowKpa, m_tireYellow))
        return;
    m_tireRed = redKpa;
    m_tireYellow = yellowKpa;
    emit thresholdsChanged();
    emit changed();                       // tire colours depend on the thresholds
}

void VehicleDataController::applyVehiclePacket(const QJsonObject &obj)
{
    const QJsonObject b = obj.value(QStringLiteral("battery")).toObject();
    const bool wasValid = m_battValid;
    m_battValid = b.value(QStringLiteral("valid")).toBool();
    m_battPercent = qBound(0, b.value(QStringLiteral("percent")).toInt(), 100);
    m_battMv = b.value(QStringLiteral("mv")).toInt();
    m_battMa = b.value(QStringLiteral("ma")).toInt();
    m_charging = b.value(QStringLiteral("charging")).toBool();

    const QJsonArray t = obj.value(QStringLiteral("tires")).toArray();
    for (int i = 0; i < 4; ++i) {
        const QJsonObject o = (i < t.size()) ? t.at(i).toObject() : QJsonObject();
        m_tire[i].online = o.value(QStringLiteral("online")).toBool();
        m_tire[i].valid = o.value(QStringLiteral("valid")).toBool();
        m_tire[i].fault = o.value(QStringLiteral("fault")).toBool();
        m_tire[i].lowDtc = o.value(QStringLiteral("lowDtc")).toBool();
        m_tire[i].kPa = o.value(QStringLiteral("kPa")).toDouble();
        m_tire[i].tempC = o.value(QStringLiteral("tempC")).toDouble();
        m_tire[i].ecu = o.value(QStringLiteral("ecu")).toInt();
        m_tire[i].idx = o.value(QStringLiteral("idx")).toInt();
    }
    const QJsonObject mir = obj.value(QStringLiteral("mirrors")).toObject();
    m_mirrorLeft = mir.value(QStringLiteral("left")).toBool();
    m_mirrorRight = mir.value(QStringLiteral("right")).toBool();
    m_vehicleState = obj.value(QStringLiteral("vehicleState")).toString(QStringLiteral("UNKNOWN"));

    // Existing screens (Energy, Home widgets) read VehicleController: feed the real values.
    if (m_vehicle && m_linked && m_battValid) {
        m_vehicle->setBatteryLevel(m_battPercent / 100.0);
        m_vehicle->setCharging(m_charging);
    } else if (m_vehicle && wasValid && !m_battValid) {
        m_vehicle->setBatteryLevel(0.78);          // INA219 / ECU2 lost: back to the default value
        m_vehicle->setCharging(false);
    }
    emit changed();
}

void VehicleDataController::setLinked(bool linked)
{
    if (m_linked == linked)
        return;
    m_linked = linked;
    if (!linked) {
        m_battValid = false;
        m_charging = false;
        m_mirrorLeft = m_mirrorRight = false;
        m_vehicleState = QStringLiteral("UNKNOWN");
        for (Tire &t : m_tire)
            t = Tire();
        if (m_vehicle) {                  // "app shows default values when not connected"
            m_vehicle->setBatteryLevel(0.78);
            m_vehicle->setCharging(false);
        }
    }
    emit changed();
}
