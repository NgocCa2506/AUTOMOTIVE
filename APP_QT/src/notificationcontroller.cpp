#include "core/UpdateText.h"
#include "notificationcontroller.h"
#include "esp32controller.h"
#include "core/NotificationText.h"

#include <QDateTime>

using namespace NotificationText;

static const char *kindName(int k)
{
    switch (k) {
    case KindDtc: return "dtc";
    case KindBattery: return "battery";
    case KindOta: return "ota";
    case KindEcu: return "ecu";
    case 5: return "update";
    default: return "other";
    }
}

static int kindOf(const QString &s)
{
    if (s == QStringLiteral("dtc")) return KindDtc;
    if (s == QStringLiteral("battery")) return KindBattery;
    if (s == QStringLiteral("ota")) return KindOta;
    if (s == QStringLiteral("ecu")) return KindEcu;
    if (s == QStringLiteral("update")) return 5;
    return 0;
}

static int posOf(const QJsonValue &v)
{
    const QString p = v.toString();
    if (p == QStringLiteral("FL")) return 0;
    if (p == QStringLiteral("FR")) return 1;
    if (p == QStringLiteral("RL")) return 2;
    if (p == QStringLiteral("RR")) return 3;
    return -1;
}

static QString u8(const std::string &s) { return QString::fromUtf8(s.c_str()); }

NotificationController::NotificationController(Esp32Controller *esp32, QObject *parent)
    : QObject(parent)
    , m_esp32(esp32)
{
    connect(m_esp32, &Esp32Controller::notificationsReceived, this, &NotificationController::applyPacket);
    connect(m_esp32, &Esp32Controller::resultReceived, this, &NotificationController::applyResult);
    connect(m_esp32, &Esp32Controller::connectedChanged, this, [this]() {
        if (!m_esp32->isConnected() && m_clearingEcu > 0) {
            m_clearingEcu = 0;
            m_actionMessage = QStringLiteral("Mất kết nối với xe");
            emit actionMessageChanged();
        }
        emit changed();
    });
}

bool NotificationController::linked() const { return m_esp32->isConnected(); }

QString NotificationController::formatTime(const QJsonValue &unix)
{
    if (!unix.isDouble())
        return QStringLiteral("Không rõ thời gian");
    return QDateTime::fromSecsSinceEpoch(qint64(unix.toDouble())).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss"));
}

QVariantMap NotificationController::itemMap(const QJsonObject &o) const
{
    const int kind = kindOf(o.value(QStringLiteral("kind")).toString());
    const int ecu = o.value(QStringLiteral("ecu")).toInt();
    const bool active = o.value(QStringLiteral("active")).toBool();
    const uint32_t dtc = o.value(QStringLiteral("dtc")).toString().toUInt(nullptr, 16);
    const std::string ver = o.value(QStringLiteral("version")).toString().toStdString();
    const std::string msg = o.value(QStringLiteral("message")).toString().toStdString();
    Summary s;
    if (kind == 5)                                       /* phase 9: update offer */
        s = UpdateText::offerSummary(ecu, ver, o.value(QStringLiteral("running")).toString().toStdString(),
                                     o.value(QStringLiteral("decision")).toString().toStdString(),
                                     o.value(QStringLiteral("download")).toString().toStdString(), msg);
    else if (kind == KindOta)                            /* phase 9: result code */
        s = UpdateText::otaSummary(ecu, o.value(QStringLiteral("result")).toString().toStdString(),
                                   o.value(QStringLiteral("success")).toBool(), ver, msg);
    else
        s = summary(kind, ecu, dtc, posOf(o.value(QStringLiteral("pos"))), active,
                    o.value(QStringLiteral("percent")).toInt(), o.value(QStringLiteral("success")).toBool(), ver, msg);
    static const char *const sev[] = { "info", "ok", "warning", "error" };
    QVariantMap m;
    m.insert(QStringLiteral("id"), o.value(QStringLiteral("id")).toInt());
    m.insert(QStringLiteral("kind"), QString::fromLatin1(kindName(kind)));
    m.insert(QStringLiteral("ecu"), ecu);
    m.insert(QStringLiteral("read"), o.value(QStringLiteral("read")).toBool());
    m.insert(QStringLiteral("active"), active);
    m.insert(QStringLiteral("title"), u8(s.title));
    m.insert(QStringLiteral("subtitle"), u8(s.subtitle));
    m.insert(QStringLiteral("severity"), QString::fromLatin1(sev[s.severity]));
    m.insert(QStringLiteral("timeText"), formatTime(o.value(QStringLiteral("time"))));
    return m;
}

QVariantList NotificationController::items() const
{
    QVariantList l;
    for (const QJsonValue &v : m_items)
        l.append(itemMap(v.toObject()));
    return l;
}

int NotificationController::unreadCount() const
{
    int n = 0;
    for (const QJsonValue &v : m_items)
        if (!v.toObject().value(QStringLiteral("read")).toBool())
            ++n;
    return n;
}

QJsonObject NotificationController::find(int id) const
{
    for (const QJsonValue &v : m_items)
        if (v.toObject().value(QStringLiteral("id")).toInt() == id)
            return v.toObject();
    return QJsonObject();
}

QVariantMap NotificationController::item(int id) const
{
    const QJsonObject o = find(id);
    return o.isEmpty() ? QVariantMap() : itemMap(o);
}

static QVariantMap row(const QString &label, const QString &value, const QString &color = QString())
{
    QVariantMap r;
    r.insert(QStringLiteral("label"), label);
    r.insert(QStringLiteral("value"), value);
    r.insert(QStringLiteral("color"), color);
    return r;
}

QVariantList NotificationController::detailRows(int id) const
{
    QVariantList rows;
    const QJsonObject o = find(id);
    if (o.isEmpty())
        return rows;
    const int kind = kindOf(o.value(QStringLiteral("kind")).toString());
    const int ecu = o.value(QStringLiteral("ecu")).toInt();
    const bool active = o.value(QStringLiteral("active")).toBool();
    if (kind == KindDtc) {
        const QString hex = o.value(QStringLiteral("dtc")).toString();
        const DtcInfo d = dtcInfo(ecu, hex.toUInt(nullptr, 16), posOf(o.value(QStringLiteral("pos"))));
        rows.append(row(QStringLiteral("Mã lỗi"), o.value(QStringLiteral("text")).toString() + QStringLiteral("  (0x") + hex + QLatin1Char(')'),
                        QStringLiteral("#FFB800")));
        rows.append(row(QStringLiteral("Tên"), u8(d.name)));
        rows.append(row(QStringLiteral("Vị trí"), u8(d.location)));
        rows.append(row(QStringLiteral("Trạng thái"), active ? QStringLiteral("Đang lỗi") : QStringLiteral("Đã hết"),
                        active ? QStringLiteral("#FF3B30") : QStringLiteral("#4EB93D")));
        rows.append(row(QStringLiteral("Số lần"), QString::number(o.value(QStringLiteral("occurrence")).toInt())));
        rows.append(row(QStringLiteral("Lần đầu"), formatTime(o.value(QStringLiteral("firstTime")))));
        rows.append(row(QStringLiteral("Lần gần nhất"), formatTime(o.value(QStringLiteral("lastTime")))));
        const auto ff = decodeFreezeFrame(ecu, o.value(QStringLiteral("freezeFrame")).toString().toStdString());
        for (const auto &p : ff)
            rows.append(row(u8(p.first), u8(p.second)));
        rows.append(row(QStringLiteral("Mô tả"), u8(d.description)));
    } else if (kind == KindBattery) {
        rows.append(row(QStringLiteral("Mức pin"), QString::number(o.value(QStringLiteral("percent")).toInt()) + QLatin1Char('%'),
                        QStringLiteral("#FF3B30")));
        rows.append(row(QStringLiteral("Trạng thái"), active ? QStringLiteral("Pin yếu") : QStringLiteral("Đã ổn / đang sạc")));
        rows.append(row(QStringLiteral("Thời gian"), formatTime(o.value(QStringLiteral("time")))));
        rows.append(row(QStringLiteral("Mô tả"), QStringLiteral("Pin 3S dưới 20%. Hãy sạc pin; dưới 30% không thể cập nhật phần mềm.")));
    } else if (kind == 5) {                              /* phase 9: update offer */
        const UpdateText::OfferActions a = UpdateText::offerActions(o.value(QStringLiteral("decision")).toString().toStdString(),
                                                                    o.value(QStringLiteral("download")).toString().toStdString(),
                                                                    m_esp32->isConnected(), false);
        rows.append(row(QStringLiteral("ECU"), QStringLiteral("MCU%1").arg(ecu)));
        rows.append(row(QStringLiteral("Phiên bản mới"), o.value(QStringLiteral("version")).toString(), QStringLiteral("#00A3FF")));
        rows.append(row(QStringLiteral("Đang chạy"), o.value(QStringLiteral("running")).toString()));
        rows.append(row(QStringLiteral("Trạng thái"), u8(a.state)));
        rows.append(row(QStringLiteral("Cài đặt"), QStringLiteral("Khi chọn \"Cập nhật và tắt máy\" hoặc \"Cập nhật và khởi động lại\" ở biểu tượng ổ khóa. "
                                                               "Lỗi khi cập nhật → xe tự khôi phục phiên bản đang chạy.")));
        rows.append(row(QStringLiteral("Thời gian"), formatTime(o.value(QStringLiteral("time")))));
    } else if (kind == KindOta) {
        const QString r = o.value(QStringLiteral("result")).toString();
        const bool ok = r.isEmpty() ? o.value(QStringLiteral("success")).toBool() : r == QStringLiteral("updated");
        rows.append(row(QStringLiteral("ECU"), QStringLiteral("MCU%1").arg(ecu)));
        rows.append(row(QStringLiteral("Phiên bản đang chạy"), o.value(QStringLiteral("version")).toString()));
        rows.append(row(QStringLiteral("Kết quả"), r.isEmpty() ? (ok ? QStringLiteral("Thành công") : QStringLiteral("Thất bại"))
                                                               : u8(UpdateText::resultText(r.toStdString())),
                        ok ? QStringLiteral("#4EB93D") : (r == QStringLiteral("restored") ? QStringLiteral("#FFB800") : QStringLiteral("#FF3B30"))));
        rows.append(row(QStringLiteral("Chi tiết"), o.value(QStringLiteral("message")).toString()));
        rows.append(row(QStringLiteral("Thời gian"), formatTime(o.value(QStringLiteral("time")))));
    } else if (kind == KindEcu) {
        rows.append(row(QStringLiteral("ECU"), QStringLiteral("MCU%1").arg(ecu)));
        rows.append(row(QStringLiteral("Trạng thái"), active ? QStringLiteral("Mất kết nối") : QStringLiteral("Đã kết nối lại"),
                        active ? QStringLiteral("#FF3B30") : QStringLiteral("#4EB93D")));
        rows.append(row(QStringLiteral("Thời gian"), formatTime(o.value(QStringLiteral("time")))));
        rows.append(row(QStringLiteral("Mô tả"), QStringLiteral("Không nhận được dữ liệu CAN của ECU dù đang cấp nguồn. Kiểm tra dây CAN và nguồn ECU.")));
    }
    return rows;
}

void NotificationController::markRead(int id)
{
    QJsonObject c;
    c.insert(QStringLiteral("cmd"), QStringLiteral("notifRead"));
    c.insert(QStringLiteral("id"), id);
    m_esp32->sendJson(c);
}

void NotificationController::markAllRead()
{
    QJsonObject c;
    c.insert(QStringLiteral("cmd"), QStringLiteral("notifReadAll"));
    m_esp32->sendJson(c);
}

void NotificationController::remove(int id)
{
    QJsonObject c;
    c.insert(QStringLiteral("cmd"), QStringLiteral("notifDelete"));
    c.insert(QStringLiteral("id"), id);
    m_esp32->sendJson(c);
}

void NotificationController::clearDtc(int ecu)
{
    if (ecu < 1 || ecu > 3 || !m_esp32->isConnected())
        return;
    QJsonObject c;
    c.insert(QStringLiteral("cmd"), QStringLiteral("clearDtc"));
    c.insert(QStringLiteral("ecu"), ecu);
    m_esp32->sendJson(c);
    m_clearingEcu = ecu;
    m_actionMessage = QStringLiteral("Đang xóa lỗi MCU%1...").arg(ecu);
    emit actionMessageChanged();
}

void NotificationController::applyPacket(const QJsonObject &obj)
{
    m_items = obj.value(QStringLiteral("items")).toArray();
    emit changed();
}

void NotificationController::applyResult(const QJsonObject &obj)
{
    if (obj.value(QStringLiteral("cmd")).toString() != QStringLiteral("clearDtc"))
        return;
    const int ecu = obj.value(QStringLiteral("ecu")).toInt(m_clearingEcu);
    m_clearingEcu = 0;
    m_actionMessage = obj.value(QStringLiteral("success")).toBool()
                          ? QStringLiteral("Đã xóa lỗi MCU%1").arg(ecu)
                          : QStringLiteral("Không xóa được lỗi MCU%1: %2").arg(ecu).arg(obj.value(QStringLiteral("message")).toString());
    emit actionMessageChanged();
}
