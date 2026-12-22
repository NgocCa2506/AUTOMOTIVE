import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0

Rectangle {
    id: root
    color: Theme.dark ? "#151515" : "#FFFFFF"
    radius: 15
    property int selectedTire: 0
    signal backPressed()
    clip: true

    Text {
        id: title
        anchors.left: parent.left
        anchors.leftMargin: parent.width * 0.08
        anchors.top: parent.top
        anchors.topMargin: Math.max(12, parent.height * 0.07)
        text: "Tire Pressure"
        color: Theme.colors.textSecondary
        font.family: Theme.typography.family
        font.pixelSize: Math.max(16, Math.min(24, parent.width * 0.075))
        font.bold: true
    }

    Text {
        id: backButton
        anchors.right: parent.right
        anchors.rightMargin: parent.width * 0.07
        anchors.top: parent.top
        anchors.topMargin: Math.max(10, parent.height * 0.055)
        text: "‹"
        color: Theme.colors.textPrimary
        font.pixelSize: Math.max(30, Math.min(42, parent.width * 0.13))
        font.bold: false
        width: 30
        height: 42
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: root.backPressed()
        }
    }

    GridLayout {
        id: tireGrid
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: title.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: parent.width * 0.10
        anchors.rightMargin: parent.width * 0.08
        anchors.topMargin: Math.max(12, parent.height * 0.07)
        anchors.bottomMargin: Math.max(10, parent.height * 0.07)
        columns: 2
        rows: 2
        rowSpacing: Math.max(8, parent.height * 0.045)
        columnSpacing: Math.max(10, parent.width * 0.06)

        RamonTirePressureInfo {
            Layout.fillWidth: true
            Layout.fillHeight: true
            title: "Front L"
            value: 20
            stateColor: "#FFB800"
            warning: true
        }
        RamonTirePressureInfo {
            Layout.fillWidth: true
            Layout.fillHeight: true
            title: "Front R"
            value: 28
            stateColor: Theme.colors.textPrimary
        }
        RamonTirePressureInfo {
            Layout.fillWidth: true
            Layout.fillHeight: true
            title: "Back L"
            value: 10
            stateColor: "#FF0000"
            error: true
        }
        RamonTirePressureInfo {
            Layout.fillWidth: true
            Layout.fillHeight: true
            title: "Back R"
            value: 28
            stateColor: Theme.colors.textPrimary
        }
    }


}
