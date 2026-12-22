#include "esp32controller.h"
#include "vehiclecontroller.h"
#include "vehicledatacontroller.h"

#include <QDateTime>
#include <QDebug>
#include <QJsonDocument>
#include <QSerialPortInfo>

static const int SYNC_RETRY_MS = 2000;

Esp32Controller::Esp32Controller(VehicleController *vehicleCtrl, VehicleDataController *vehicleData, QObject *parent)
    : QObject(parent)
    , m_framer(8192)
    , m_watchdog(3000)
    , m_vehicle(vehicleCtrl)
    , m_data(vehicleData)
{
    m_clock.start();
    connect(&m_serial, &QSerialPort::readyRead, this, &Esp32Controller::onReadyRead);
    connect(&m_serial, &QSerialPort::errorOccurred, this, &Esp32Controller::onErrorOccurred);

    // Hot-plug: look for the CP2102 every 2 s while the port is closed.
    connect(&m_reconnectTimer, &QTimer::timeout, this, [this]() {
        if (!m_serial.isOpen())
            tryConnect();
    });
    m_reconnectTimer.start(2000);

    // Link supervision + sync retry.
    connect(&m_tickTimer, &QTimer::timeout, this, &Esp32Controller::onTick);
    m_tickTimer.start(250);

    // Qt dashboard -> ESP32 for lock / light (stored in the ESP32 NVS).
    if (m_vehicle) {
        m_lastSentLock = m_vehicle->centralLock();
        m_lastSentLight = m_vehicle->lightControl();
        connect(m_vehicle, &VehicleController::vehicleChanged, this, [this]() {
            if (m_isUpdatingFromEsp32 || !m_serial.isOpen())
                return;
            if (m_vehicle->centralLock() != m_lastSentLock) {
                m_lastSentLock = m_vehicle->centralLock();
                sendCommand(QStringLiteral("setLock"), m_lastSentLock);
            }
            if (m_vehicle->lightControl() != m_lastSentLight) {
                m_lastSentLight = m_vehicle->lightControl();
                sendCommand(QStringLiteral("setLight"), m_lastSentLight);
            }
        });
    }

    tryConnect();
}

Esp32Controller::~Esp32Controller()
{
    if (m_serial.isOpen())
        m_serial.close();
}

bool Esp32Controller::isPortOpen() const { return m_serial.isOpen(); }
QString Esp32Controller::portName() const { return m_serial.portName(); }
QString Esp32Controller::ipAddress() const { return m_ipAddress; }

void Esp32Controller::tryConnect()
{
    if (m_serial.isOpen())
        return;

    QString targetPort = qEnvironmentVariable("SMARTUI_ESP32_PORT");   // manual override, e.g. ttyUSB1
    if (targetPort.isEmpty()) {
        const auto available = QSerialPortInfo::availablePorts();
        for (const QSerialPortInfo &info : available) {
            if (LinkProtocol::isEsp32Port(info.hasVendorIdentifier() && info.hasProductIdentifier(),
                                          info.vendorIdentifier(), info.productIdentifier())) {
                targetPort = info.portName();
                break;
            }
        }
    }
    if (targetPort.isEmpty())
        return;                                    // no ESP32 plugged in: stay "Không kết nối với xe"

    m_serial.setPortName(targetPort);
    m_serial.setBaudRate(115200);
    m_serial.setDataBits(QSerialPort::Data8);
    m_serial.setParity(QSerialPort::NoParity);
    m_serial.setStopBits(QSerialPort::OneStop);
    m_serial.setFlowControl(QSerialPort::NoFlowControl);

    if (m_serial.open(QIODevice::ReadWrite)) {
        // The DevKit auto-reset circuit uses DTR/RTS: release both so the ESP32 keeps running.
        m_serial.setDataTerminalReady(false);
        m_serial.setRequestToSend(false);
        m_framer = LinkProtocol::LineFramer(8192);
        m_watchdog.reset();
        qDebug() << "[ESP32] port opened:" << targetPort;
        emit connectedChanged();
        sendSync();
    } else {
        qWarning() << "[ESP32] cannot open" << targetPort << m_serial.errorString()
                   << "(user in group dialout?)";
    }
}

void Esp32Controller::disconnectDevice()
{
    if (m_serial.isOpen())
        m_serial.close();
    m_watchdog.reset();
    if (!m_ipAddress.isEmpty()) {
        m_ipAddress.clear();
        emit ipAddressChanged();
    }
    setLinked(false);
    emit connectedChanged();
}

void Esp32Controller::sendSync()
{
    m_lastSyncMs = nowMs();
    if (m_serial.isOpen())
        m_serial.write("{\"cmd\":\"sync\"}\n");
}

void Esp32Controller::onTick()
{
    const bool alive = m_serial.isOpen() && m_watchdog.connected(nowMs());
    setLinked(alive);
    // Phase 8: the PC clock is the time source of the gateway when it has no Wi-Fi / NTP.
    if (alive && quint32(nowMs() - m_lastTimeSentMs) >= 60000u)
        sendTime();
    // No answer yet (ESP32 was resetting while the port opened, or link lost): ask again.
    if (m_serial.isOpen() && !alive && quint32(nowMs() - m_lastSyncMs) >= quint32(SYNC_RETRY_MS))
        sendSync();
}

void Esp32Controller::sendTime()
{
    m_lastTimeSentMs = nowMs();
    QJsonObject c;
    c.insert(QStringLiteral("cmd"), QStringLiteral("setTime"));
    c.insert(QStringLiteral("unix"), double(QDateTime::currentSecsSinceEpoch()));
    sendJson(c);
}

void Esp32Controller::setLinked(bool linked)
{
    if (m_data)
        m_data->setLinked(linked);
    if (m_linked == linked)
        return;
    m_linked = linked;
    if (linked)
        sendTime();                                // gateway clock for DTC / notification times (phase 8)
    qDebug() << "[ESP32] vehicle link" << (linked ? "UP" : "DOWN");
    emit connectedChanged();
}

void Esp32Controller::onErrorOccurred(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::ResourceError || error == QSerialPort::DeviceNotFoundError) {
        qWarning() << "[ESP32] serial port error:" << m_serial.errorString();
        disconnectDevice();
    }
}

void Esp32Controller::onReadyRead()
{
    const QByteArray chunk = m_serial.readAll();
    const std::vector<std::string> lines = m_framer.feed(chunk.constData(), size_t(chunk.size()));
    for (const std::string &l : lines)
        parseJsonPacket(QByteArray(l.data(), int(l.size())));
}

void Esp32Controller::parseJsonPacket(const QByteArray &data)
{
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return;                                    // debug text of the ESP32: ignored

    m_watchdog.onValidPacket(nowMs());
    setLinked(true);
    emit packetReceived(QString::fromUtf8(data));

    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type.isEmpty() || type == QStringLiteral("state")) {
        applyState(obj);
    } else if (type == QStringLiteral("hello")) {
        sendSync();                                // ESP32 rebooted: get everything again
        sendTime();
    } else if (type == QStringLiteral("vehicle")) {
        if (m_data)
            m_data->applyVehiclePacket(obj);
    } else if (type == QStringLiteral("settings")) {
        emit settingsReceived(obj.value(QStringLiteral("data")));
    } else if (type == QStringLiteral("result")) {
        emit resultReceived(obj);
    } else if (type == QStringLiteral("notifications")) {
        emit notificationsReceived(obj);
    } else if (type == QStringLiteral("updates")) {
        emit updatesReceived(obj);
    } else if (type == QStringLiteral("powerSeq")) {
        emit powerSeqReceived(obj);
    }
}

void Esp32Controller::applyState(const QJsonObject &obj)
{
    if (m_vehicle) {
        m_isUpdatingFromEsp32 = true;              // no echo back to the ESP32
        if (obj.contains(QStringLiteral("lock"))) {
            const bool lockState = obj.value(QStringLiteral("lock")).toBool();
            m_lastSentLock = lockState;
            m_vehicle->setCentralLock(lockState);
        }
        if (obj.contains(QStringLiteral("light"))) {
            const bool lightState = obj.value(QStringLiteral("light")).toBool();
            m_lastSentLight = lightState;
            m_vehicle->setLightControl(lightState);
        }
        m_isUpdatingFromEsp32 = false;
    }
    if (obj.contains(QStringLiteral("warn"))) {
        const bool w = obj.value(QStringLiteral("warn")).toBool();
        if (w != m_warn) {
            m_warn = w;
            emit warnStateChanged();
        }
    }
    if (obj.contains(QStringLiteral("ip"))) {
        const QString ip = obj.value(QStringLiteral("ip")).toString();
        if (m_ipAddress != ip) {
            m_ipAddress = ip;
            emit ipAddressChanged();
        }
    }
}

void Esp32Controller::sendCommand(const QString &cmd, bool value)
{
    if (!m_serial.isOpen())
        return;
    if (cmd == QStringLiteral("setWarning") && value != m_warn) {
        m_warn = value;                            // local echo: the ESP32 confirms with a state line
        emit warnStateChanged();
    }
    const QString json = QStringLiteral("{\"cmd\":\"%1\",\"value\":%2}\n")
                             .arg(cmd, value ? QStringLiteral("true") : QStringLiteral("false"));
    m_serial.write(json.toUtf8());
}

void Esp32Controller::sendJson(const QJsonObject &obj)
{
    if (!m_serial.isOpen())
        return;
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    data.append('\n');
    m_serial.write(data);
}

void Esp32Controller::sendCustomJson(const QString &json)
{
    if (!m_serial.isOpen())
        return;
    QByteArray data = json.toUtf8();
    if (!data.endsWith('\n'))
        data.append('\n');
    m_serial.write(data);
}
