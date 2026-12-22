// MenuButton.qml  (phase 9) – rounded text button of LockMenu / update dialogs. Qt 5.12 compatible.
import QtQuick 2.12
import App.Theme 1.0

Rectangle {
    id: b
    property alias text: label.text
    property color accent: Theme.dark ? "#FFFFFF" : "#1B1B24"
    signal clicked()
    width: Math.max(110, label.implicitWidth + 32)
    height: 44
    radius: 12
    color: area.pressed ? Qt.rgba(accent.r, accent.g, accent.b, 0.25) : "transparent"
    border.width: 1
    border.color: enabled ? accent : "#555555"
    opacity: enabled ? 1.0 : 0.4
    Text {
        id: label
        anchors.centerIn: parent
        color: b.enabled ? b.accent : "#777777"
        font.family: Theme.typography.family
        font.pixelSize: 15
        font.bold: true
    }
    MouseArea {
        id: area
        anchors.fill: parent
        enabled: b.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: b.clicked()
    }
}
