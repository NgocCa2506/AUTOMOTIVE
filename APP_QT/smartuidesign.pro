QT += core gui quick quickcontrols2 network qml svg webview serialport
CONFIG += c++11

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += $$PWD/src
MOC_DIR = build/moc
OBJECTS_DIR = build/obj
RCC_DIR = build/rcc

SOURCES += \
        src/appbackend.cpp \
        src/core/LinkProtocol.cpp \
        src/core/NotificationText.cpp \
        src/notificationcontroller.cpp \
        src/core/VehicleLogic.cpp \
        src/core/UpdateText.cpp \
        src/updatecontroller.cpp \
        src/settingssync.cpp \
        src/vehicledatacontroller.cpp \
        src/climatecontroller.cpp \
        src/esp32controller.cpp \
        src/main.cpp \
        src/mediacontroller.cpp \
        src/quicksettingscontroller.cpp \
        src/vehiclecontroller.cpp

HEADERS += \
        src/appbackend.h \
        src/core/LinkProtocol.h \
        src/core/NotificationText.h \
        src/notificationcontroller.h \
        src/core/VehicleLogic.h \
        src/core/UpdateText.h \
        src/updatecontroller.h \
        src/settingssync.h \
        src/vehicledatacontroller.h \
        src/climatecontroller.h \
        src/esp32controller.h \
        src/mediacontroller.h \
        src/quicksettingscontroller.h \
        src/vehiclecontroller.h

RESOURCES += qml.qrc

# Make the App.* QML modules visible to Qt Creator's code model / Designer.
QML_IMPORT_PATH = $$PWD/qml

# Additional import path used to resolve QML modules just for Qt Quick Designer
QML_DESIGNER_IMPORT_PATH = $$PWD/qml

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# Qt 5.12.2 headers can trigger deprecated-copy diagnostics with newer GCC.
# These are compiler/header compatibility warnings, not application errors.
gcc|clang {
    QMAKE_CXXFLAGS += -Wno-deprecated-copy
}
