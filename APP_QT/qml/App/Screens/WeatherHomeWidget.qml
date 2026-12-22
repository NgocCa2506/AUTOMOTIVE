import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: widget
        property SystemController controller
        property url iconSource
        signal opened()

        width: parent ? parent.width : owner.homeWidgetWidth
        height: parent ? parent.height : owner.homeWidgetHeight
        radius: Theme.metrics.cardRadius
        neomorph: true
        color: Theme.colors.tile

        Item {
            anchors.fill: parent
            anchors.margins: 24

            RowLayout {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                Text {
                    Layout.fillWidth: true
                    text: widget.controller.city
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.subtitle
                    font.weight: Theme.typography.weightBold
                }
            }

            Column {
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                spacing: 4
                Text {
                    text: widget.controller.weatherTemp + "°"
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: 52
                    font.weight: Theme.typography.weightBold
                }
                Text {
                    text: widget.controller.weatherCondition
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.caption
                }
                Text {
                    text: "Chance of Rain: " + widget.controller.rainChance + "%"
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.caption
                }
                Text {
                    text: "Humidity " + widget.controller.humidity + "%"
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.caption
                }
            }

            Image {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 6
                width: 116; height: 116
                source: widget.iconSource
                fillMode: Image.PreserveAspectFit
                smooth: true; mipmap: true
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: widget.opened()
        }
    
}
