import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {

        property var owner
        id: chip
        property url icon
        property string title
        property string subtitle
        property bool active: false
        signal clicked()

        padding: 18
        background: Surface {
            radius: 20
            color: active ? Theme.colors.accent : Theme.colors.tile
            neomorph: true
            pressed: chipMouse.pressed
        }

        contentItem: RowLayout {
            spacing: 10

            AppIcon {
                Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                source: chip.icon
                size: 28
                color: chip.active ? Theme.colors.onaccent : Theme.colors.icon
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                spacing: 1

                Text {
                    text: chip.title
                    color: chip.active ? Theme.colors.onaccent : Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.subtitle
                    font.weight: Theme.typography.weightMedium
                }

                Text {
                    text: chip.subtitle
                    color: chip.active ? Qt.rgba(1, 1, 1, 0.72) : Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.caption
                }
            }

            Item {
                Layout.fillWidth: true
            }
        }

        MouseArea {
            id: chipMouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: chip.clicked()
        }
    
}
