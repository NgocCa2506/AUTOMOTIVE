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

        Item {
            anchors.fill: parent
            anchors.margins: 24
            Column {
                anchors.left: parent.left
                anchors.top: parent.top
                spacing: 8
                Row {
                    spacing: 12
                    AppIcon { source: Icons.nav; size: 32; color: Theme.colors.accent }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "Navigation"
                        color: Theme.colors.textPrimary
                        font.family: Theme.typography.family
                        font.pixelSize: Theme.typography.subtitle
                        font.weight: Theme.typography.weightBold
                    }
                }
                Text {
                    text: "Home via Shennan Ave"
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.caption
                }
            }
            Row {
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                spacing: 28
                Column {
                    spacing: 2
                    Text { text: "18 min"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 32; font.weight: Theme.typography.weightBold }
                    Text { text: "ETA 00:35"; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                }
                Column {
                    spacing: 2
                    Text { text: "7.8 km"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 32; font.weight: Theme.typography.weightBold }
                    Text { text: "Light traffic"; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                }
            }
            AppIcon {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                source: Icons.road
                size: 82
                color: Theme.colors.accent
                opacity: 0.28
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: widget.controller.navIndex = 5
        }
    
}
