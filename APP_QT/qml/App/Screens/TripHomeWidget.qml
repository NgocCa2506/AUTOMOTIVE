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
                AppIcon { source: Icons.road; size: 32; color: Theme.colors.accent }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Trip"
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.subtitle
                    font.weight: Theme.typography.weightBold
                }
            }
            Row {
                spacing: 26
                Column {
                    Text { text: "128 km"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 34; font.weight: Theme.typography.weightBold }
                    Text { text: "Today"; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                }
                Column {
                    Text { text: "16.2"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 34; font.weight: Theme.typography.weightBold }
                    Text { text: "kWh / 100 km"; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                }
            }
            Text {
                text: "Avg speed 42 km/h • 3 stops"
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.caption
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: widget.controller.navIndex = 5
        }
    
}
