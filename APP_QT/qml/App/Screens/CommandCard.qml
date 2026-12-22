import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {

        property var owner
        id: cmd
        property url icon
        property string text

        padding: 18

        background: Surface {
            radius: 18
            color: Theme.colors.tile
            neomorph: true
            pressed: commandMouse.pressed
        }

        contentItem: RowLayout {
            spacing: 18

            AppIcon {
                Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                source: cmd.icon
                size: 30
                color: Theme.colors.accent
            }

            Text {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: cmd.text
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.subtitle
                font.weight: Theme.typography.weightMedium
                elide: Text.ElideRight
            }
        }

        MouseArea {
            id: commandMouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: appBackend.executeVoiceCommand(cmd.text)
        }
    
}
