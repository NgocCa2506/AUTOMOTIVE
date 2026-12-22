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

        width: parent ? parent.width : owner.homeWidgetWidth
        height: parent ? parent.height : owner.homeWidgetHeight
        radius: Theme.metrics.cardRadius
        neomorph: true
        color: Theme.colors.tile

        Column {
            anchors.fill: parent
            anchors.margins: 26
            spacing: 16
            Row {
                spacing: 12
                AppIcon { source: Icons.battery; size: 32; color: Theme.colors.success }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Battery"
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.subtitle
                }
            }
            Text {
                text: Math.round(widget.controller.batteryLevel * 100) + "%"
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: 52
                font.weight: Theme.typography.weightBold
            }
            Rectangle {
                width: parent.width
                height: 16
                radius: 8
                color: Theme.colors.sliderTrack
                Rectangle {
                    width: parent.width * widget.controller.batteryLevel
                    height: parent.height
                    radius: parent.radius
                    color: Theme.colors.success
                }
            }
            Text {
                text: widget.controller.rangeKm + " km range"
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.subtitle
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: widget.controller.navIndex = 6
        }
    
}
