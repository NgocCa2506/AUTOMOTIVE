import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {

        property var owner
        id: tile
        property url icon
        property string title
        property string value
        property color accent: Theme.colors.accent
        signal clicked()

        padding: 18

        background: Surface {
            radius: Theme.metrics.cardRadius
            color: Theme.colors.tile
            neomorph: true
            pressed: tileMouse.pressed
        }

        contentItem: RowLayout {
            spacing: 16

            AppIcon {
                Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                source: tile.icon
                size: 34
                color: tile.accent
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                spacing: 3

                Text { text: tile.title; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.subtitle; font.weight: Theme.typography.weightBold }
                Text { text: tile.value; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
            }

            Item {
                Layout.fillWidth: true
            }
        }

        MouseArea {
            id: tileMouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: tile.clicked()
        }
    
}
