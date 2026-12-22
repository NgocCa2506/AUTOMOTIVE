import QtQuick 2.12
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0

ColumnLayout {
    id: info
    property string title: ""
    property int value: 28
    property string valueText: ""          // phase 7: real value ("100.6"), "--" without data
    property string unit: "psi"
    property string detail: ""             // phase 7: e.g. "25.1 °C · OK"
    property bool selected: false          // phase 7: the tire clicked on the car
    property color stateColor: Theme.colors.textPrimary
    property bool warning: false
    property bool error: false
    spacing: 1

    Text {
        Layout.fillWidth: true
        text: (info.selected ? "▸ " : "") + info.title
        color: info.stateColor
        font.family: Theme.typography.family
        font.pixelSize: Math.max(15, Math.min(22, info.width * 0.20))
        font.bold: true
        elide: Text.ElideRight
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Math.max(5, info.width * 0.08)

        ColumnLayout {
            Layout.alignment: Qt.AlignLeft | Qt.AlignTop
            spacing: 0
            Text {
                text: info.valueText.length > 0 ? info.valueText : info.value
                color: info.stateColor
                font.family: Theme.typography.family
                font.pixelSize: Math.max(22, Math.min(30, info.width * 0.36))
                font.bold: true
            }
            Text {
                text: info.unit
                color: info.stateColor
                font.family: Theme.typography.family
                font.pixelSize: info.valueText.length > 0 ? Math.max(12, Math.min(16, info.width * 0.16))
                                                          : Math.max(22, Math.min(30, info.width * 0.36))
                font.bold: true
            }
            Text {
                visible: info.detail.length > 0
                text: info.detail
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Math.max(9, Math.min(12, info.width * 0.11))
            }
        }

        AppIcon {
            visible: info.warning || info.error
            Layout.alignment: Qt.AlignCenter
            size: 22
            source: Icons.warning
            color: info.stateColor
        }
    }
}
