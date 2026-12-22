import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: accent
        property string title
        property color swatchColor
        property bool selected: false
        signal picked()

        radius: 18
        color: Theme.colors.surfaceVariant
        neomorph: true
        pressed: mouse.pressed || selected
        implicitHeight: 72

        RowLayout {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 14

            Rectangle {
                Layout.alignment: Qt.AlignVCenter
                width: 36
                height: 36
                radius: 18
                color: accent.swatchColor
                border.width: accent.selected ? 3 : 0
                border.color: Theme.colors.textPrimary
            }

            Text {
                Layout.fillWidth: true
                text: accent.title
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.subtitle
                font.weight: Theme.typography.weightMedium
                elide: Text.ElideRight
            }

        }

        Rectangle {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            width: 9
            height: 9
            radius: 4.5
            visible: accent.selected
            color: Theme.colors.success
        }

        MouseArea {
            id: mouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: accent.picked()
        }
    
}
