import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {
    id: page
    property SystemController controller
    padding: 30



    contentItem: RowLayout {
        spacing: Theme.metrics.spacing

        Surface {
            Layout.preferredWidth: 430
            Layout.fillHeight: true
            radius: Theme.metrics.cardRadius
            color: Theme.colors.tile
            neomorph: true

            Image {
                anchors.centerIn: parent
                width: parent.width * 0.86
                height: parent.height * 0.78
                source: Icons.carTopView
                fillMode: Image.PreserveAspectFit
                smooth: true
            }
            Text {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.margins: 20
                text: "Vehicle status"
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: 28
                font.weight: Theme.typography.weightBold
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 2
            rowSpacing: Theme.metrics.spacing
            columnSpacing: Theme.metrics.spacing
            StatusTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.lock; title: "Doors"; value: page.controller.centralLock ? "All locked" : "Unlocked"; accent: page.controller.centralLock ? Theme.colors.success : Theme.colors.danger; onClicked: vehicleControls.toggleCentralLock() }
            StatusTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.trunk; title: "Trunk"; value: page.controller.trunkOpen ? "Open" : "Closed"; accent: page.controller.trunkOpen ? Theme.colors.danger : Theme.colors.success; onClicked: vehicleControls.toggleTrunk() }
            StatusTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.bulb; title: "Lights"; value: page.controller.lightControl ? "On" : "Auto"; accent: page.controller.lightControl ? Theme.colors.success : Theme.colors.accent; onClicked: vehicleControls.toggleLightControl() }
            StatusTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.warning; title: "Warnings"; value: page.controller.windowsClosed ? "No critical alerts" : "Window open"; accent: page.controller.windowsClosed ? Theme.colors.success : Theme.colors.danger; onClicked: vehicleControls.windowsClosed = !vehicleControls.windowsClosed }
            StatusTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.road; title: "Tire pressure"; value: page.controller.tirePressureWarning >= 0 ? "Check tire " + (page.controller.tirePressureWarning + 1) : "36 / 36 / 35 / 36 PSI"; accent: page.controller.tirePressureWarning >= 0 ? Theme.colors.danger : Theme.colors.accent; onClicked: vehicleControls.tirePressureWarning = page.controller.tirePressureWarning >= 0 ? -1 : 2 }
            StatusTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.info; title: "Service"; value: page.controller.vehicleMoving ? "Inspect after trip" : "Due in 2,400 km"; accent: Theme.colors.iconMuted; onClicked: vehicleControls.vehicleMoving = !vehicleControls.vehicleMoving }
        }
    }
}
