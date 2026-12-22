#include "settingssync.h"
#include "appbackend.h"
#include "climatecontroller.h"
#include "esp32controller.h"
#include "quicksettingscontroller.h"
#include "vehicledatacontroller.h"

#include <QDebug>
#include <QJsonArray>
#include <QStringList>

static const int SETTINGS_VERSION = 1;

static QJsonArray toJsonArray(const QVariantList &l)
{
    QJsonArray a;
    for (const QVariant &v : l)
        a.append(v.toString());
    return a;
}

static QStringList toStringList(const QJsonValue &v)
{
    QStringList l;
    for (const QJsonValue &x : v.toArray())
        l.append(x.toString());
    return l;
}

SettingsSync::SettingsSync(AppBackend *app, ClimateController *climate, QuickSettingsController *quick,
                           VehicleDataController *vehicleData, Esp32Controller *esp32, QObject *parent)
    : QObject(parent)
    , m_app(app)
    , m_climate(climate)
    , m_quick(quick)
    , m_vehicleData(vehicleData)
    , m_esp32(esp32)
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(500);
    connect(&m_debounce, &QTimer::timeout, this, &SettingsSync::pushNow);

    connect(m_app, &AppBackend::settingsChanged, this, &SettingsSync::onLocalChanged);
    connect(m_climate, &ClimateController::climateChanged, this, &SettingsSync::onLocalChanged);
    connect(m_quick, &QuickSettingsController::quickSettingsChanged, this, &SettingsSync::onLocalChanged);
    connect(m_vehicleData, &VehicleDataController::thresholdsChanged, this, &SettingsSync::onLocalChanged);
    connect(m_esp32, &Esp32Controller::settingsReceived, this, &SettingsSync::onSettingsReceived);
    connect(m_esp32, &Esp32Controller::connectedChanged, this, &SettingsSync::onConnectedChanged);
}

QJsonObject SettingsSync::collect() const
{
    QJsonObject app;
    app.insert(QStringLiteral("darkTheme"), m_app->darkTheme());
    app.insert(QStringLiteral("textureEnabled"), m_app->textureEnabled());
    app.insert(QStringLiteral("wifiOn"), m_app->wifiOn());
    app.insert(QStringLiteral("autoLock"), m_app->autoLock());
    app.insert(QStringLiteral("driverAssist"), m_app->driverAssist());
    app.insert(QStringLiteral("ecoMode"), m_app->ecoMode());
    app.insert(QStringLiteral("homeWidgets"), toJsonArray(m_app->homeWidgets()));
    app.insert(QStringLiteral("homeWidgetSizes"), toJsonArray(m_app->homeWidgetSizes()));
    app.insert(QStringLiteral("homeTexture"), m_app->homeTexture());
    app.insert(QStringLiteral("driverProfile"), m_app->driverProfile());
    app.insert(QStringLiteral("themePreset"), m_app->themePreset());

    QJsonObject climate;
    climate.insert(QStringLiteral("driverTemp"), double(m_climate->driverTemp()));
    climate.insert(QStringLiteral("passengerTemp"), double(m_climate->passengerTemp()));
    climate.insert(QStringLiteral("fanSpeed"), double(m_climate->fanSpeed()));
    climate.insert(QStringLiteral("autoMode"), m_climate->autoMode());
    climate.insert(QStringLiteral("acOn"), m_climate->acOn());
    climate.insert(QStringLiteral("defrostOn"), m_climate->defrostOn());
    climate.insert(QStringLiteral("seatHeatOn"), m_climate->seatHeatOn());

    QJsonObject quick;
    quick.insert(QStringLiteral("cellularOn"), m_quick->cellularOn());
    quick.insert(QStringLiteral("bluetoothOn"), m_quick->bluetoothOn());
    quick.insert(QStringLiteral("notificationsMuted"), m_quick->notificationsMuted());
    quick.insert(QStringLiteral("hotspotOn"), m_quick->hotspotOn());
    quick.insert(QStringLiteral("volume"), double(m_quick->volume()));
    quick.insert(QStringLiteral("brightness"), double(m_quick->brightness()));

    QJsonObject vehicle;
    vehicle.insert(QStringLiteral("tireRedKpa"), m_vehicleData->tireRedKpa());
    vehicle.insert(QStringLiteral("tireYellowKpa"), m_vehicleData->tireYellowKpa());

    QJsonObject all;
    all.insert(QStringLiteral("v"), SETTINGS_VERSION);
    all.insert(QStringLiteral("app"), app);
    all.insert(QStringLiteral("climate"), climate);
    all.insert(QStringLiteral("quick"), quick);
    all.insert(QStringLiteral("vehicle"), vehicle);
    return all;
}

void SettingsSync::apply(const QJsonObject &s)
{
    m_applying = true;                       // setters emit change signals: do not echo them back
    const QJsonObject app = s.value(QStringLiteral("app")).toObject();
    if (app.contains(QStringLiteral("darkTheme")))      m_app->setDarkTheme(app.value(QStringLiteral("darkTheme")).toBool());
    if (app.contains(QStringLiteral("textureEnabled"))) m_app->setTextureEnabled(app.value(QStringLiteral("textureEnabled")).toBool());
    if (app.contains(QStringLiteral("wifiOn")))         m_app->setWifiOn(app.value(QStringLiteral("wifiOn")).toBool());
    if (app.contains(QStringLiteral("autoLock")))       m_app->setAutoLock(app.value(QStringLiteral("autoLock")).toBool());
    if (app.contains(QStringLiteral("driverAssist")))   m_app->setDriverAssist(app.value(QStringLiteral("driverAssist")).toBool());
    if (app.contains(QStringLiteral("ecoMode")))        m_app->setEcoMode(app.value(QStringLiteral("ecoMode")).toBool());
    if (app.contains(QStringLiteral("homeWidgets")))
        m_app->setHomeWidgetLists(toStringList(app.value(QStringLiteral("homeWidgets"))),
                                  toStringList(app.value(QStringLiteral("homeWidgetSizes"))));
    if (app.contains(QStringLiteral("homeTexture")))    m_app->setHomeTexture(app.value(QStringLiteral("homeTexture")).toString());
    if (app.contains(QStringLiteral("driverProfile")))  m_app->setDriverProfile(app.value(QStringLiteral("driverProfile")).toString());
    if (app.contains(QStringLiteral("themePreset")))    m_app->setThemePreset(app.value(QStringLiteral("themePreset")).toString());

    const QJsonObject c = s.value(QStringLiteral("climate")).toObject();
    if (c.contains(QStringLiteral("driverTemp")))    m_climate->setDriverTemp(c.value(QStringLiteral("driverTemp")).toDouble());
    if (c.contains(QStringLiteral("passengerTemp"))) m_climate->setPassengerTemp(c.value(QStringLiteral("passengerTemp")).toDouble());
    if (c.contains(QStringLiteral("fanSpeed")))      m_climate->setFanSpeed(c.value(QStringLiteral("fanSpeed")).toDouble());
    if (c.contains(QStringLiteral("autoMode")))      m_climate->setAutoMode(c.value(QStringLiteral("autoMode")).toBool());
    if (c.contains(QStringLiteral("acOn")))          m_climate->setAcOn(c.value(QStringLiteral("acOn")).toBool());
    if (c.contains(QStringLiteral("defrostOn")))     m_climate->setDefrostOn(c.value(QStringLiteral("defrostOn")).toBool());
    if (c.contains(QStringLiteral("seatHeatOn")))    m_climate->setSeatHeatOn(c.value(QStringLiteral("seatHeatOn")).toBool());

    const QJsonObject q = s.value(QStringLiteral("quick")).toObject();
    if (q.contains(QStringLiteral("cellularOn")))         m_quick->setCellularOn(q.value(QStringLiteral("cellularOn")).toBool());
    if (q.contains(QStringLiteral("bluetoothOn")))        m_quick->setBluetoothOn(q.value(QStringLiteral("bluetoothOn")).toBool());
    if (q.contains(QStringLiteral("notificationsMuted"))) m_quick->setNotificationsMuted(q.value(QStringLiteral("notificationsMuted")).toBool());
    if (q.contains(QStringLiteral("hotspotOn")))          m_quick->setHotspotOn(q.value(QStringLiteral("hotspotOn")).toBool());
    if (q.contains(QStringLiteral("volume")))             m_quick->setVolume(q.value(QStringLiteral("volume")).toDouble());
    if (q.contains(QStringLiteral("brightness")))         m_quick->setBrightness(q.value(QStringLiteral("brightness")).toDouble());

    const QJsonObject v = s.value(QStringLiteral("vehicle")).toObject();
    if (v.contains(QStringLiteral("tireRedKpa")) || v.contains(QStringLiteral("tireYellowKpa")))
        m_vehicleData->setThresholds(v.value(QStringLiteral("tireRedKpa")).toDouble(m_vehicleData->tireRedKpa()),
                                     v.value(QStringLiteral("tireYellowKpa")).toDouble(m_vehicleData->tireYellowKpa()));
    m_applying = false;
}

void SettingsSync::onLocalChanged()
{
    if (m_applying || !m_synced)
        return;                              // before the first sync: the ESP32 copy wins
    m_debounce.start();
}

void SettingsSync::onSettingsReceived(const QJsonValue &data)
{
    if (data.isObject()) {
        apply(data.toObject());
        qDebug() << "[Settings] applied from ESP32";
    } else {
        qDebug() << "[Settings] ESP32 has no settings yet: sending the current ones";
    }
    if (!m_synced) {
        m_synced = true;
        emit syncedChanged();
    }
    if (!data.isObject())
        pushNow();
}

void SettingsSync::onConnectedChanged()
{
    if (!m_esp32->isConnected() && m_synced) {
        m_synced = false;                    // next connection: take the ESP32 copy again
        m_debounce.stop();
        emit syncedChanged();
    }
}

void SettingsSync::pushNow()
{
    if (!m_synced || !m_esp32->isConnected())
        return;
    QJsonObject cmd;
    cmd.insert(QStringLiteral("cmd"), QStringLiteral("setSettings"));
    cmd.insert(QStringLiteral("data"), collect());
    m_esp32->sendJson(cmd);
}
