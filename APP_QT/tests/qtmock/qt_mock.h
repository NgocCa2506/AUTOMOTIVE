/* [TEST ONLY] Declarations of the Qt 5.12 API used by the NEW C++ files of APP_QT (phase 7+), for a
 * g++ -fsyntax-only check on machines without Qt (tests/qtmock/check.sh). Signatures follow Qt 5.12.
 * It does NOT replace building with qmake: it only catches typos / wrong calls early. */
#pragma once
#include <cstdint>
#include <cstddef>
#include <functional>
#include <vector>
#include <string>
#include <initializer_list>
#define Q_OBJECT
#define Q_PROPERTY(...)
#define Q_INVOKABLE
#define Q_UNUSED(x) (void)x;
#define signals public
#define slots
#define emit
#define QStringLiteral(s) QString(s)
typedef double qreal; typedef int64_t qint64; typedef uint32_t quint32; typedef uint16_t quint16; typedef uint8_t quint8;
template <class T> const T& qBound(const T& a, const T& v, const T& b) { return v < a ? a : (b < v ? b : v); }
bool qFuzzyCompare(double, double);
class QByteArray { public: QByteArray(); QByteArray(const char*); QByteArray(const char*, int); const char* constData() const; int size() const;
  QByteArray& append(char); QByteArray& append(const QByteArray&); bool endsWith(char) const; bool isEmpty() const; };
class QString { public: QString(); QString(const char*); static QString fromUtf8(const QByteArray&); static QString fromLatin1(const char*);
  QByteArray toUtf8() const; bool isEmpty() const; void clear(); QString arg(const QString&, const QString&) const; QString arg(int) const;
  bool operator==(const QString&) const; bool operator!=(const QString&) const; bool operator<(const QString&) const;
  uint32_t toUInt(bool* ok = nullptr, int base = 10) const; std::string toStdString() const; static QString number(int); QString arg(const QString&) const;
  QString arg(int, int) const; };
struct QLatin1Char { explicit QLatin1Char(char); };
QString operator+(const QString&, const QString&); QString operator+(const QString&, QLatin1Char);
QString qEnvironmentVariable(const char*);
class QStringList { public: QStringList(); QStringList(std::initializer_list<QString>); QStringList mid(int) const; void append(const QString&); int size() const; QString first() const;
  bool operator!=(const QStringList&) const; bool operator==(const QStringList&) const; const QString* begin() const; const QString* end() const; };
class QVariantMap; class QVariant { public: QVariant(); QVariant(const QVariantMap&); QVariant(bool); QVariant(int); QVariant(double); QVariant(const QString&); QString toString() const; };
class QVariantMap { public: void insert(const QString&, const QVariant&); };
class QVariantList { public: bool isEmpty() const; void append(const QVariant&); const QVariant* begin() const; const QVariant* end() const; };
inline QVariant toVariant(const QVariantMap&);
class QJsonArray; class QJsonObject;
class QJsonValue { public: QJsonValue(); QJsonValue(bool); QJsonValue(int); QJsonValue(double); QJsonValue(const QString&); QJsonValue(const char*);
  QJsonValue(const QJsonObject&); QJsonValue(const QJsonArray&);
  bool isObject() const; bool isDouble() const; bool toBool(bool d = false) const; int toInt(int d = 0) const; double toDouble(double d = 0) const;
  QString toString() const; QString toString(const QString&) const; QJsonObject toObject() const; QJsonArray toArray() const; };
class QJsonArray { public: QJsonArray(); void append(const QJsonValue&); int size() const; QJsonValue at(int) const;
  const QJsonValue* begin() const; const QJsonValue* end() const; };
class QJsonObject { public: QJsonObject(); void insert(const QString&, const QJsonValue&); QJsonValue value(const QString&) const; bool contains(const QString&) const; bool isEmpty() const; };
struct QJsonParseError { enum ParseError { NoError }; ParseError error; };
class QJsonDocument { public: enum JsonFormat { Indented, Compact }; QJsonDocument(); explicit QJsonDocument(const QJsonObject&);
  static QJsonDocument fromJson(const QByteArray&, QJsonParseError* = nullptr); bool isObject() const; QJsonObject object() const; QByteArray toJson(JsonFormat) const; };
class QObject { public: explicit QObject(QObject* parent = nullptr); virtual ~QObject();
  template <class A, class B, class C, class D> static void connect(const A*, B, const C*, D) {}
};
class QTimer : public QObject { public: template <class O, class F> static void singleShot(int, const O*, F) {} void start(int); void start(); void stop(); void setSingleShot(bool); void setInterval(int); void timeout(); };
class QDateTime { public: static QDateTime fromSecsSinceEpoch(qint64); static qint64 currentSecsSinceEpoch(); QString toString(const QString&) const; };
class QElapsedTimer { public: void start(); qint64 elapsed() const; };
class QIODevice { public: enum OpenModeFlag { ReadOnly = 1, WriteOnly = 2, ReadWrite = 3 }; };
class QSerialPort : public QObject { public:
  enum SerialPortError { NoError, DeviceNotFoundError, PermissionError, OpenError, ResourceError };
  enum DataBits { Data8 = 8 }; enum Parity { NoParity }; enum StopBits { OneStop = 1 }; enum FlowControl { NoFlowControl };
  void setPortName(const QString&); QString portName() const; bool setBaudRate(int); bool setDataBits(DataBits); bool setParity(Parity);
  bool setStopBits(StopBits); bool setFlowControl(FlowControl); bool open(QIODevice::OpenModeFlag); void close(); bool isOpen() const;
  bool setDataTerminalReady(bool); bool setRequestToSend(bool); QString errorString() const; QByteArray readAll(); qint64 write(const QByteArray&);
  qint64 write(const char*); void readyRead(); void errorOccurred(SerialPortError); };
class QSerialPortInfo { public: static std::vector<QSerialPortInfo> availablePorts(); QString portName() const; bool hasVendorIdentifier() const;
  bool hasProductIdentifier() const; quint16 vendorIdentifier() const; quint16 productIdentifier() const; };
class QDebug { public: QDebug& operator<<(const char*); QDebug& operator<<(const QString&); QDebug& operator<<(bool); };
QDebug qDebug(); QDebug qWarning();
class QCoreApplication { public: static QStringList arguments(); static QString applicationFilePath(); static void quit(); };
class QProcess { public: static bool startDetached(const QString&, const QStringList&); };
class QNetworkAccessManager : public QObject {}; class QNetworkReply : public QObject {};
class QSettings : public QObject { public: QSettings(const QString&, const QString&); };
