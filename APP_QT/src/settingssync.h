#ifndef SETTINGSSYNC_H
#define SETTINGSSYNC_H

/**
 * All settings of the app are stored in the ESP32 (NVS), phase 7:
 *  - on connect the ESP32 sends {"type":"settings","data":{...}} -> applied at once
 *    (data null = nothing stored yet -> the app sends its current settings)
 *  - every local change -> {"cmd":"setSettings","data":{whole object}} 500 ms after the last change
 *  - nothing is sent before the ESP32 settings were received (defaults must not overwrite them)
 *  - without ESP32 the app runs with the default values (no local storage)
 * Format: {"v":1,"app":{...},"climate":{...},"quick":{...},"vehicle":{...}}  (APP_QT/docs/SETTINGS.md)
 */

#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QTimer>

class AppBackend;
class ClimateController;
class QuickSettingsController;
class VehicleDataController;
class Esp32Controller;

class SettingsSync : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool synced READ synced NOTIFY syncedChanged)

public:
    SettingsSync(AppBackend *app, ClimateController *climate, QuickSettingsController *quick,
                 VehicleDataController *vehicleData, Esp32Controller *esp32, QObject *parent = nullptr);

    bool synced() const { return m_synced; }
    QJsonObject collect() const;
    void apply(const QJsonObject &settings);

signals:
    void syncedChanged();

private slots:
    void onLocalChanged();
    void onSettingsReceived(const QJsonValue &data);
    void onConnectedChanged();
    void pushNow();

private:
    AppBackend *m_app;
    ClimateController *m_climate;
    QuickSettingsController *m_quick;
    VehicleDataController *m_vehicleData;
    Esp32Controller *m_esp32;
    QTimer m_debounce;
    bool m_applying = false;
    bool m_synced = false;
};

#endif // SETTINGSSYNC_H
