#ifndef NOTIFICATIONCONTROLLER_H
#define NOTIFICATIONCONTROLLER_H

/**
 * Notification list kept by the ESP32 (phase 8), shown in the notification card of the vehicle page.
 * Data: {"type":"notifications"} lines (ESP32/docs/GATEWAY_API.md); texts: core/NotificationText.
 * QML: context property "notifications".
 */

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class Esp32Controller;

class NotificationController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)       // newest first, see itemMap()
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int unreadCount READ unreadCount NOTIFY changed)
    Q_PROPERTY(bool linked READ linked NOTIFY changed)
    Q_PROPERTY(QString actionMessage READ actionMessage NOTIFY actionMessageChanged)
    Q_PROPERTY(bool clearing READ clearing NOTIFY actionMessageChanged)

public:
    explicit NotificationController(Esp32Controller *esp32, QObject *parent = nullptr);

    QVariantList items() const;
    int count() const { return m_items.size(); }
    int unreadCount() const;
    bool linked() const;
    QString actionMessage() const { return m_actionMessage; }
    bool clearing() const { return m_clearingEcu > 0; }

    /** id, kind ("dtc" "battery" "ota" "ecu"), ecu, read, active, title, subtitle, severity
     *  ("error" "warning" "ok" "info"), timeText */
    Q_INVOKABLE QVariantMap item(int id) const;
    /** label / value rows of the detail page */
    Q_INVOKABLE QVariantList detailRows(int id) const;
    Q_INVOKABLE void markRead(int id);
    Q_INVOKABLE void markAllRead();
    Q_INVOKABLE void remove(int id);
    Q_INVOKABLE void clearDtc(int ecu);              // UDS 14 FFFFFF on that ECU

    void applyPacket(const QJsonObject &obj);        // from Esp32Controller
    void applyResult(const QJsonObject &obj);
    static QString formatTime(const QJsonValue &unix);

signals:
    void changed();
    void actionMessageChanged();

private:
    QVariantMap itemMap(const QJsonObject &o) const;
    QJsonObject find(int id) const;

    Esp32Controller *m_esp32;
    QJsonArray m_items;
    int m_clearingEcu = 0;
    QString m_actionMessage;
};

#endif // NOTIFICATIONCONTROLLER_H
