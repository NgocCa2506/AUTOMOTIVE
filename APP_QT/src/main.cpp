#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>
#include <QFile>
#include <QIODevice>
#include <QtWebView>

#include "appbackend.h"
#include "climatecontroller.h"
#include "esp32controller.h"
#include "notificationcontroller.h"
#include "settingssync.h"
#include "updatecontroller.h"
#include "vehicledatacontroller.h"
#include "mediacontroller.h"
#include "quicksettingscontroller.h"
#include "vehiclecontroller.h"

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    // Qt 5.12 WebEngine/WebView can fail to paint on some modern Linux GPU stacks.
    // Force Chromium to use software compositing for this legacy Qt runtime.
    if (!qEnvironmentVariableIsSet("QTWEBENGINE_CHROMIUM_FLAGS"))
        qputenv("QTWEBENGINE_CHROMIUM_FLAGS",
                "--disable-gpu --disable-gpu-compositing --no-sandbox");

    QGuiApplication app(argc, argv);
    // Qt 5.12 QtWebView requires initialization immediately after
    // constructing the QGuiApplication on Linux (WebEngine backend).
    QtWebView::initialize();

    QQmlApplicationEngine engine;
    AppBackend appBackend;
    QuickSettingsController quickSettings;
    MediaController mediaController;
    VehicleController vehicleController;
    ClimateController climateController;
    VehicleDataController vehicleData(&vehicleController);
    Esp32Controller esp32Controller(&vehicleController, &vehicleData);
    NotificationController notificationController(&esp32Controller);
    UpdateController updateController(&esp32Controller, &vehicleData);
    SettingsSync settingsSync(&appBackend, &climateController, &quickSettings, &vehicleData, &esp32Controller);

    // Resolve App.* QML modules (Components, Screens, Controllers) shipped in
    // the resource tree, so QML can `import App.Components` instead of "../".
    engine.addImportPath(QStringLiteral("qrc:/qml"));

    engine.rootContext()->setContextProperty(QStringLiteral("appBackend"), &appBackend);
    engine.rootContext()->setContextProperty(QStringLiteral("quickControls"), &quickSettings);
    engine.rootContext()->setContextProperty(QStringLiteral("mediaControls"), &mediaController);
    engine.rootContext()->setContextProperty(QStringLiteral("vehicleControls"), &vehicleController);
    engine.rootContext()->setContextProperty(QStringLiteral("climateControls"), &climateController);
    engine.rootContext()->setContextProperty(QStringLiteral("esp32"), &esp32Controller);
    engine.rootContext()->setContextProperty(QStringLiteral("vehicleData"), &vehicleData);
    engine.rootContext()->setContextProperty(QStringLiteral("settingsSync"), &settingsSync);
    engine.rootContext()->setContextProperty(QStringLiteral("notificationCenter"), &notificationController);
    engine.rootContext()->setContextProperty(QStringLiteral("updateCenter"), &updateController);

    // QtWebView on Qt 5.12 cannot load qrc:/ URLs directly. Build the HTML
    // from the bundled resources and inline the API-key config before passing
    // it to WebView::loadHtml().
    QString googleMapHtml;
    {
        QFile htmlFile(QStringLiteral(":/web/map.html"));
        QFile configFile(QStringLiteral(":/web/google_maps_config.js"));
        if (htmlFile.open(QIODevice::ReadOnly | QIODevice::Text) &&
            configFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            googleMapHtml = QString::fromUtf8(htmlFile.readAll());
            const QString config = QString::fromUtf8(configFile.readAll());
            googleMapHtml.replace(
                QStringLiteral("<script src=\"google_maps_config.js\"></script>"),
                QStringLiteral("<script>\n") + config + QStringLiteral("\n</script>"));
        }
    }
    engine.rootContext()->setContextProperty(QStringLiteral("googleMapHtml"), googleMapHtml);

    const QUrl url(QStringLiteral("qrc:/main.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl)
                QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);
    engine.load(url);

    return app.exec();
}
