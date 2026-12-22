import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: pill
        property string label
        signal clicked()
        radius: height / 2
        neomorph: true
        pressed: mouse.pressed
        color: Theme.colors.tile
        implicitHeight: 36
        implicitWidth: textItem.implicitWidth + 28

        Text {
            id: textItem
            anchors.centerIn: parent
            text: pill.label
            color: Theme.colors.textPrimary
            font.family: Theme.typography.family
            font.pixelSize: 14
            font.weight: Theme.typography.weightMedium
        }

        MouseArea {
            id: mouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: pill.clicked()
        }
    
}
