import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: mode
        property string title
        property url icon
        property bool selected: false
        signal picked()

        radius: 18
        color: selected ? Theme.colors.accent : Theme.colors.surfaceVariant
        neomorph: true
        pressed: mouse.pressed || selected
        implicitHeight: 62

        Row {
            anchors.centerIn: parent
            spacing: 12
            AppIcon {
                anchors.verticalCenter: parent.verticalCenter
                source: mode.icon
                size: 24
                color: mode.selected ? Theme.colors.onaccent : Theme.colors.icon
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: mode.title
                color: mode.selected ? Theme.colors.onaccent : Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.subtitle
                font.weight: Theme.typography.weightMedium
            }
        }

        MouseArea {
            id: mouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: mode.picked()
        }
    
}
