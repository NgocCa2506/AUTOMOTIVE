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
            spacing: 12
            Row {
                spacing: 12
                AppIcon { source: Icons.briefcase; size: 30; color: Theme.colors.accent }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Commute"
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.subtitle
                    font.weight: Theme.typography.weightBold
                }
            }
            Text {
                text: "Design review"
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: 30
                font.weight: Theme.typography.weightBold
                elide: Text.ElideRight
            }
            Text {
                text: "10:30 • Hybrid room"
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.caption
            }
            Text {
                text: "Leave in 12 min • ETA 18 min"
                color: Theme.colors.success
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.caption
                font.weight: Theme.typography.weightMedium
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: widget.controller.navIndex = 9
        }
    
}
