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
            anchors.margins: 24
            spacing: 16
            Row {
                spacing: 12
                AppIcon { source: Icons.fan; size: 32; color: Theme.colors.accent }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Climate"
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.subtitle
                    font.weight: Theme.typography.weightBold
                }
            }
            Row {
                spacing: 36
                Column {
                    Text { text: widget.controller.driverTemp.toFixed(1) + "°"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 40; font.weight: Theme.typography.weightBold }
                    Text { text: "Driver"; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                }
                Column {
                    Text { text: widget.controller.passengerTemp.toFixed(1) + "°"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 40; font.weight: Theme.typography.weightBold }
                    Text { text: "Passenger"; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                }
            }
            Row {
                spacing: 14
                AppIcon { source: Icons.seat; size: 24; color: Theme.colors.iconMuted }
                AppIcon { source: Icons.defrost; size: 24; color: Theme.colors.iconMuted }
                AppIcon { source: Icons.fan; size: 24; color: Theme.colors.success }
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: widget.controller.navIndex = 7
        }
    
}
