#ifndef VEHICLEDATACONTROLLER_H
#define VEHICLEDATACONTROLLER_H

/**
 * Vehicle data received from the ESP32 gateway ({"type":"vehicle"} lines, phase 7):
 * battery % / charging (INA219), 4 tires (BMP280), mirrors (IR). Display rules in core/VehicleLogic.
 * QML: context property "vehicleData".
 */

#include <QObject>
#include <QJsonObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class VehicleController;

class VehicleDataController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool linked READ linked NOTIFY changed)
    Q_PROPERTY(bool batteryValid READ batteryValid NOTIFY changed)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY changed)
    Q_PROPERTY(double batteryVoltage READ batteryVoltage NOTIFY changed)
    Q_PROPERTY(int batteryCurrent READ batteryCurrent NOTIFY changed)
    Q_PROPERTY(bool charging READ charging NOTIFY changed)
    Q_PROPERTY(bool batteryLow READ batteryLow NOTIFY changed)
    Q_PROPERTY(QString batteryColor READ batteryColor NOTIFY changed)       // "red" "green" "white" "unknown"
    Q_PROPERTY(QVariantList tires READ tires NOTIFY changed)                // 4 x map, see tireMap()
    Q_PROPERTY(bool anyTireFault READ anyTireFault NOTIFY changed)
    Q_PROPERTY(bool mirrorLeft READ mirrorLeft NOTIFY changed)
    Q_PROPERTY(bool mirrorRight READ mirrorRight NOTIFY changed)
    Q_PROPERTY(QString vehicleState READ vehicleState NOTIFY changed)
    Q_PROPERTY(double tireRedKpa READ tireRedKpa WRITE setTireRedKpa NOTIFY thresholdsChanged)
    Q_PROPERTY(double tireYellowKpa READ tireYellowKpa WRITE setTireYellowKpa NOTIFY thresholdsChanged)

public:
    explicit VehicleDataController(VehicleController *vehicle = nullptr, QObject *parent = nullptr);

    bool linked() const { return m_linked; }
    bool batteryValid() const { return m_linked && m_battValid; }
    int batteryPercent() const { return m_battPercent; }
    double batteryVoltage() const { return m_battMv / 1000.0; }
    int batteryCurrent() const { return m_battMa; }
    bool charging() const { return batteryValid() && m_charging; }
    bool batteryLow() const;
    QString batteryColor() const;
    QVariantList tires() const;
    bool anyTireFault() const;
    bool mirrorLeft() const { return m_linked && m_mirrorLeft; }
    bool mirrorRight() const { return m_linked && m_mirrorRight; }
    QString vehicleState() const { return m_vehicleState; }
    double tireRedKpa() const { return m_tireRed; }
    double tireYellowKpa() const { return m_tireYellow; }

    void setTireRedKpa(double kPa);
    void setTireYellowKpa(double kPa);
    void setThresholds(double redKpa, double yellowKpa);

    /** priority: warning blink > lock blink > IR obstacle (core/VehicleLogic) */
    Q_INVOKABLE bool mirrorLit(bool irObstacle, bool lockBlinkRunning, bool warningBlinking, bool blinkPhaseOn) const;
    /** tire 0..3 = FL FR RL RR: pos, label, online, valid, fault (sensor), lowDtc (low pressure DTC), blink (fault || lowDtc),
     *  kPa, tempC, level ("red" "yellow" "good" "unknown"), ecu, idx */
    Q_INVOKABLE QVariantMap tireMap(int index) const;

    void applyVehiclePacket(const QJsonObject &obj);   // from Esp32Controller
    void setLinked(bool linked);                       // false: values back to "unknown"

signals:
    void changed();
    void thresholdsChanged();

private:
    struct Tire {
        bool online = false, valid = false, fault = false, lowDtc = false;
        double kPa = 0.0, tempC = 0.0;
        int ecu = 0, idx = 0;
    };

    VehicleController *m_vehicle = nullptr;
    bool m_linked = false;
    bool m_battValid = false;
    int m_battPercent = 0;
    int m_battMv = 0;
    int m_battMa = 0;
    bool m_charging = false;
    Tire m_tire[4];
    bool m_mirrorLeft = false;
    bool m_mirrorRight = false;
    QString m_vehicleState = QStringLiteral("UNKNOWN");
    double m_tireRed;
    double m_tireYellow;
};

#endif // VEHICLEDATACONTROLLER_H
