#include "updatecontroller.h"
#include "esp32controller.h"
#include "vehicledatacontroller.h"
#include "core/UpdateText.h"

#include <QCoreApplication>
#include <QDebug>
#include <QProcess>
#include <QTimer>

static QString u8(const std::string &s) { return QString::fromUtf8(s.c_str()); }

UpdateController::UpdateController(Esp32Controller *esp32, VehicleDataController *vehicleData, QObject *parent)
    : QObject(parent)
    , m_esp32(esp32)
    , m_vehicleData(vehicleData)
{
    connect(m_esp32, &Esp32Controller::updatesReceived, this, &UpdateController::applyUpdates);
    connect(m_esp32, &Esp32Controller::powerSeqReceived, this, &UpdateController::applyPowerSeq);
    connect(m_esp32, &Esp32Controller::resultReceived, this, &UpdateController::applyResult);
    connect(m_esp32, &Esp32Controller::connectedChanged, this, &UpdateController::changed);
    connect(m_vehicleData, &VehicleDataController::changed, this, &UpdateController::changed);
}

QString UpdateController::seqStepText() const
{
    return u8(UpdateText::stepText(m_seq.value(QStringLiteral("step")).toString().toStdString()));
}

QVariantList UpdateController::results() const
{
    QVariantList l;
    for (const QJsonValue &v : m_seq.value(QStringLiteral("results")).toArray()) {
        const QJsonObject o = v.toObject();
        const QString r = o.value(QStringLiteral("result")).toString();
        if (r.isEmpty() || r == QStringLiteral("none"))
            continue;
        QVariantMap m;
        m.insert(QStringLiteral("ecu"), o.value(QStringLiteral("ecu")).toInt());
        m.insert(QStringLiteral("text"), u8(UpdateText::resultText(r.toStdString())));
        m.insert(QStringLiteral("version"), o.value(QStringLiteral("version")).toString());
        m.insert(QStringLiteral("ok"), r == QStringLiteral("updated"));
        l.append(m);
    }
    return l;
}

QJsonObject UpdateController::ecuObj(int ecu) const
{
    for (const QJsonValue &v : m_ecus)
        if (v.toObject().value(QStringLiteral("ecu")).toInt() == ecu)
            return v.toObject();
    return QJsonObject();
}

QVariantMap UpdateController::lockMenu() const
{
    const UpdateText::LockMenu m = UpdateText::lockMenu(m_esp32->isConnected(), m_vehicleData->vehicleState().toStdString(),
                                                        m_anyReady, m_lowBattery, m_busy);
    QVariantMap r;
    r.insert(QStringLiteral("lock"), m.lock);
    r.insert(QStringLiteral("powerOff"), m.powerOff);
    r.insert(QStringLiteral("updateOff"), m.updateOff);
    r.insert(QStringLiteral("updateRestart"), m.updateRestart);
    r.insert(QStringLiteral("start"), m.start);
    r.insert(QStringLiteral("updatesDisabled"), m.updatesDisabled);
    r.insert(QStringLiteral("note"), u8(m.note));
    return r;
}

QVariantMap UpdateController::offerActions(int ecu) const
{
    const QJsonObject e = ecuObj(ecu);
    const UpdateText::OfferActions a = UpdateText::offerActions(e.value(QStringLiteral("decision")).toString().toStdString(),
                                                                e.value(QStringLiteral("download")).toString().toStdString(),
                                                                m_esp32->isConnected() && e.value(QStringLiteral("offered")).toBool(),
                                                                m_busy);
    QVariantMap r;
    r.insert(QStringLiteral("accept"), a.accept);
    r.insert(QStringLiteral("reject"), a.reject);
    r.insert(QStringLiteral("retry"), a.retry);
    r.insert(QStringLiteral("state"), e.value(QStringLiteral("offered")).toBool() || !m_esp32->isConnected()
                                          ? u8(a.state) : QStringLiteral("Không còn bản cập nhật này"));
    r.insert(QStringLiteral("backup"), e.value(QStringLiteral("backup")).toBool());
    return r;
}

static QJsonObject cmd(const char *name, int ecu)
{
    QJsonObject o;
    o.insert(QStringLiteral("cmd"), QString::fromLatin1(name));
    o.insert(QStringLiteral("ecu"), ecu);
    return o;
}

void UpdateController::accept(int ecu)
{
    QJsonObject o = cmd("updateDecision", ecu);
    o.insert(QStringLiteral("accept"), true);
    m_esp32->sendJson(o);
}

void UpdateController::reject(int ecu)
{
    QJsonObject o = cmd("updateDecision", ecu);
    o.insert(QStringLiteral("accept"), false);
    m_esp32->sendJson(o);
}

void UpdateController::retry(int ecu) { m_esp32->sendJson(cmd("updateRetry", ecu)); }

void UpdateController::powerAction(const QString &action)
{
    QJsonObject o;
    o.insert(QStringLiteral("cmd"), QStringLiteral("powerAction"));
    o.insert(QStringLiteral("action"), action);
    m_esp32->sendJson(o);
    m_actionMessage.clear();
    emit actionMessageChanged();
}

void UpdateController::dismissResults()
{
    m_showResults = false;
    emit changed();
}

void UpdateController::applyUpdates(const QJsonObject &obj)
{
    m_ecus = obj.value(QStringLiteral("ecus")).toArray();
    m_anyReady = obj.value(QStringLiteral("anyReady")).toBool();
    m_lowBattery = obj.value(QStringLiteral("lowBattery")).toBool();
    emit changed();
}

void UpdateController::applyPowerSeq(const QJsonObject &obj)
{
    const bool wasBusy = m_busy;
    m_seq = obj;
    m_busy = obj.value(QStringLiteral("busy")).toBool();
    const QString state = obj.value(QStringLiteral("state")).toString();
    const QString action = obj.value(QStringLiteral("action")).toString();
    if (wasBusy && !m_busy && (action == QStringLiteral("updateOff")) && !results().isEmpty())
        m_showResults = true;                              // final screen after "Cập nhật và tắt máy"
    if (state == QStringLiteral("restarting") && !m_restartScheduled) {
        m_restartScheduled = true;                         // ESP32 restarts in ~2 s: restart the app too
        QTimer::singleShot(1500, this, &UpdateController::restartApp);
    }
    emit changed();
}

void UpdateController::applyResult(const QJsonObject &obj)
{
    const QString c = obj.value(QStringLiteral("cmd")).toString();
    if (c != QStringLiteral("powerAction") && c != QStringLiteral("updateDecision") && c != QStringLiteral("updateRetry"))
        return;
    m_actionMessage = obj.value(QStringLiteral("success")).toBool() ? QString() : obj.value(QStringLiteral("message")).toString();
    emit actionMessageChanged();
}

void UpdateController::restartApp()
{
    qDebug() << "[Update] system restart: restarting the IVI app";
    m_esp32->disconnectDevice();
    const QStringList args = QCoreApplication::arguments().mid(1);
    if (QProcess::startDetached(QCoreApplication::applicationFilePath(), args))
        QCoreApplication::quit();
    else
        m_restartScheduled = false;                        // could not start: stay, reconnects on its own
}
