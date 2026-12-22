import QtQuick 2.12
import QtQuick.Window 2.12
import App.Theme 1.0
import App.Screens 1.0

Window {
    id: window
    // 15.6-inch laptop target: use the available desktop area instead of
    // subtracting an arbitrary 80/100 px. This keeps the full dashboard
    // visible on common 1366x768 laptop panels.
    width: Math.min(1366, Screen.availableWidth)
    height: Math.min(768, Screen.availableHeight)
    minimumWidth: 1000
    minimumHeight: 600
    visible: true
    color: Theme.colors.background
    title: qsTr("Smart UI — Infotainment")

    Behavior on color { ColorAnimation { duration: Theme.motion.normal } }

    AppShell {
        anchors.fill: parent
    }
}
