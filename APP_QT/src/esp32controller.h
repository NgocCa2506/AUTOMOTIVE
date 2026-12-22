#ifndef ESP32CONTROLLER_H
#define ESP32CONTROLLER_H

/**
 * USB-Serial link to the ESP32 gateway (CP2102, 115200 8N1, one JSON object per line),
 * protocol v2: ESP32/docs/GATEWAY_API.md section 2.
 *  - port chosen by VID/PID 10C4:EA60 (or env SMARTUI_ESP32_PORT=ttyUSBx), no blind fallback
 *  - DTR/RTS released after open, "sync" repeated every 2 s until the ESP32 answers
 *  - connected = a valid JSON line received within the last 3 s (not just "port open")
 */

#include <QElapsedTimer>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QSerialPort>
#include <QTimer>

#include "core/LinkProtocol.h"

class VehicleController;
class VehicleDataController;

class Esp32Controller : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectedChanged)
    Q_PROPERTY(bool portOpen READ isPortOpen NOTIFY connectedChanged)
    Q_PROPERTY(QString portName READ portName NOTIFY connectedChanged)
    Q_PROPERTY(QString ipAddress READ ipAddress NOTIFY ipAddressChanged)
    Q_PROPERTY(bool warnState READ warnState NOTIFY warnStateChanged)

public:
    explicit Esp32Controller(VehicleController *vehicleCtrl = nullptr, VehicleDataController *vehicleData = nullptr,
                             QObject *parent = nullptr);
    ~Esp32Controller() override;

    bool isConnected() const { return m_linked; }
    bool isPortOpen() const;
    QString portName() const;
    QString ipAddress() const;
    bool warnState() const { return m_warn; }

    Q_INVOKABLE void sendCommand(const QString &cmd, bool value);
    Q_INVOKABLE void sendCustomJson(const QString &json);
    void sendJson(const QJsonObject &obj);
    Q_INVOKABLE void tryConnect();
    Q_INVOKABLE void disconnectDevice();

signals:
    void connectedChanged();
    void ipAddressChanged();
    void warnStateChanged();
    void packetReceived(const QString &rawPacket);
    void settingsReceived(const QJsonValue &data);        // {"type":"settings","data":...}
    void resultReceived(const QJsonObject &result);       // {"type":"result",...}
    void notificationsReceived(const QJsonObject &packet); // {"type":"notifications",...} (phase 8)
    void updatesReceived(const QJsonObject &packet);       // {"type":"updates",...}  (phase 9)
    void powerSeqReceived(const QJsonObject &packet);      // {"type":"powerSeq",...} (phase 9)

private slots:
    void onReadyRead();
    void onTick();
    void onErrorOccurred(QSerialPort::SerialPortError error);

private:
    void parseJsonPacket(const QByteArray &data);
    void applyState(const QJsonObject &obj);
    void setLinked(bool linked);
    void sendSync();
    quint32 nowMs() const { return quint32(m_clock.elapsed()); }

    QSerialPort m_serial;
    QTimer m_reconnectTimer;
    QTimer m_tickTimer;
    QElapsedTimer m_clock;
    LinkProtocol::LineFramer m_framer;
    LinkProtocol::LinkWatchdog m_watchdog;
    VehicleController *m_vehicle = nullptr;
    VehicleDataController *m_data = nullptr;

    bool m_linked = false;
    bool m_warn = false;
    bool m_isUpdatingFromEsp32 = false;
    bool m_lastSentLock = false;
    bool m_lastSentLight = false;
    quint32 m_lastSyncMs = 0;
    quint32 m_lastTimeSentMs = 0;
    void sendTime();
    QString m_ipAddress;
};

#endif // ESP32CONTROLLER_H
