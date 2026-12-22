import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: textureCard
        property string title
        property string textureMode
        property bool selected: false
        signal picked()

        radius: 18
        color: selected ? Theme.colors.surfaceVariant : Theme.colors.tile
        neomorph: true
        pressed: mouse.pressed || selected
        implicitHeight: 122

        Item {
            anchors.fill: parent
            anchors.margins: 1
            layer.enabled: true
            

            WeatherTexture {
                anchors.fill: parent
                mode: textureCard.textureMode === "weather" ? owner.controller.weatherTexture : textureCard.textureMode
                visible: textureCard.textureMode !== "none"
                opacity: Theme.dark ? 0.34 : 0.16
            }

            Rectangle {
                anchors.fill: parent
                color: Theme.dark ? Qt.rgba(0.05, 0.06, 0.08, 0.26)
                                  : Qt.rgba(1, 1, 1, 0.34)
            }
        }

        Text {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 16
            text: textureCard.title
            color: Theme.colors.textPrimary
            font.family: Theme.typography.family
            font.pixelSize: Theme.typography.subtitle
            font.weight: Theme.typography.weightBold
        }

        Text {
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.margins: 16
            text: textureCard.selected ? "Active" : "Tap to apply"
            color: textureCard.selected ? Theme.colors.success : Theme.colors.textSecondary
            font.family: Theme.typography.family
            font.pixelSize: Theme.typography.caption
            font.weight: textureCard.selected ? Theme.typography.weightMedium : Theme.typography.weightRegular
        }

        MouseArea {
            id: mouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: textureCard.picked()
        }
    
}
