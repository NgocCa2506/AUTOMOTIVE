import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0

BottonTabButton {

        property var owner
        id: t
        property real value: 18.0
        signal step(real delta)

        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: 0

        contentItem: ColumnLayout {
            spacing: 3

            AppIcon {
                Layout.alignment: Qt.AlignHCenter
                source: Icons.chevronUp
                size: 14
                color: Theme.colors.iconMuted

                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -8
                    cursorShape: Qt.PointingHandCursor
                    onClicked: t.step(0.5)
                }
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: t.value.toFixed(1)
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: 14
                font.weight: Theme.typography.weightMedium
            }

            AppIcon {
                Layout.alignment: Qt.AlignHCenter
                source: Icons.chevronDown
                size: 14
                color: Theme.colors.iconMuted
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -8
                    cursorShape: Qt.PointingHandCursor
                    onClicked: t.step(-0.5)
                }
            }
        }
    
}
