#ifndef UPDATECONTROLLER_H
#define UPDATECONTROLLER_H

/**
 * Phase 9 – firmware updates and the lock menu (QML: context property "updateCenter").
 *  - {"type":"updates"} : offers per ECU, readiness, low battery, busy
 *  - {"type":"powerSeq"}: progress of "Cập nhật và tắt máy / khởi động lại" (overlay)
 *  - accept / reject / retry an offer, power actions (start, off, updateOff, updateRestart)
 *  - "restarting" after updateRestart -> the app restarts itself (system reset from the app side)
 * Display rules: core/UpdateText (unit tested).
 */

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class Esp32Controller;
class VehicleDataController;

class UpdateController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool anyReady READ anyReady NOTIFY changed)
    Q_PROPERTY(bool lowBattery READ lowBattery NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)                 // sequence running: block the UI
    Q_PROPERTY(QString seqState READ seqState NOTIFY changed)      // idle running done restarting
    Q_PROPERTY(QString seqAction READ seqAction NOTIFY changed)
    Q_PROPERTY(int seqEcu READ seqEcu NOTIFY changed)
    Q_PROPERTY(QString seqStepText READ seqStepText NOTIFY changed)
    Q_PROPERTY(int seqPercent READ seqPercent NOTIFY changed)
    Q_PROPERTY(QString seqMessage READ seqMessage NOTIFY changed)
    Q_PROPERTY(QVariantList results READ results NOTIFY changed)   // [{ecu, text, ok}] of the last sequence
    Q_PROPERTY(bool showResults READ showResults NOTIFY changed)
    Q_PROPERTY(QString actionMessage READ actionMessage NOTIFY actionMessageChanged)

public:
    UpdateController(Esp32Controller *esp32, VehicleDataController *vehicleData, QObject *parent = nullptr);

    bool anyReady() const { return m_anyReady; }
    bool lowBattery() const { return m_lowBattery; }
    bool busy() const { return m_busy; }
    QString seqState() const { return m_seq.value(QStringLiteral("state")).toString(QStringLiteral("idle")); }
    QString seqAction() const { return m_seq.value(QStringLiteral("action")).toString(); }
    int seqEcu() const { return m_seq.value(QStringLiteral("ecu")).toInt(); }
    QString seqStepText() const;
    int seqPercent() const { return m_seq.value(QStringLiteral("percent")).toInt(); }
    QString seqMessage() const { return m_seq.value(QStringLiteral("message")).toString(); }
    QVariantList results() const;
    bool showResults() const { return m_showResults; }
    QString actionMessage() const { return m_actionMessage; }

    /** {lock, powerOff, updateOff, updateRestart, start, updatesDisabled, note} */
    Q_INVOKABLE QVariantMap lockMenu() const;
    /** {accept, reject, retry, state} for the offer of 'ecu' */
    Q_INVOKABLE QVariantMap offerActions(int ecu) const;
    Q_INVOKABLE void accept(int ecu);
    Q_INVOKABLE void reject(int ecu);
    Q_INVOKABLE void retry(int ecu);
    Q_INVOKABLE void powerAction(const QString &action);     // start off updateOff updateRestart
    Q_INVOKABLE void dismissResults();

signals:
    void changed();
    void actionMessageChanged();

private:
    void applyUpdates(const QJsonObject &obj);
    void applyPowerSeq(const QJsonObject &obj);
    void applyResult(const QJsonObject &obj);
    void restartApp();
    QJsonObject ecuObj(int ecu) const;

    Esp32Controller *m_esp32;
    VehicleDataController *m_vehicleData;
    QJsonArray m_ecus;
    QJsonObject m_seq;
    bool m_anyReady = false;
    bool m_lowBattery = false;
    bool m_busy = false;
    bool m_showResults = false;
    bool m_restartScheduled = false;
    QString m_actionMessage;
};

#endif // UPDATECONTROLLER_H
