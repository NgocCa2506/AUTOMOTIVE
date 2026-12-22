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

        function tileActive(key) {
            switch (key) {
            case "cellular": return widget.controller.cellularOn
            case "bluetooth": return widget.controller.bluetoothOn
            case "hotspot": return widget.controller.hotspotOn
            case "texture": return widget.controller.textureEnabled
            }
            return false
        }

        function toggleTile(key) {
            switch (key) {
            case "cellular":
                quickControls.toggleCellular()
                break
            case "bluetooth":
                quickControls.toggleBluetooth()
                break
            case "hotspot":
                quickControls.toggleHotspot()
                break
            case "texture":
                appBackend.textureEnabled = !widget.controller.textureEnabled
                break
            }
        }

        width: parent ? parent.width : owner.homeWidgetWidth
        height: parent ? parent.height : owner.homeWidgetHeight
        radius: Theme.metrics.cardRadius
        neomorph: true
        color: Theme.colors.tile

        GridLayout {
            anchors.fill: parent
            anchors.margins: 24
            columns: 2
            rowSpacing: 18
            columnSpacing: 18

            Repeater {
                model: [
                    { key: "cellular", icon: Icons.cellular, label: "Cellular", color: Theme.colors.accent },
                    { key: "bluetooth", icon: Icons.bluetooth, label: "Bluetooth", color: Theme.colors.accent },
                    { key: "hotspot", icon: Icons.hotspot, label: "Hotspot", color: Theme.colors.accent },
                    { key: "texture", icon: Icons.wRain, label: "Texture", color: Theme.colors.success }
                ]
                delegate: Surface {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 16
                    color: widget.tileActive(modelData.key) ? modelData.color : Theme.colors.surfaceVariant
                    neomorph: true
                    pressed: tileMouse.pressed || widget.tileActive(modelData.key)
                    scale: tileMouse.pressed ? 0.97 : 1.0
                    Row {
                        anchors.centerIn: parent
                        spacing: 10
                        AppIcon {
                            anchors.verticalCenter: parent.verticalCenter
                            source: modelData.icon
                            size: 24
                            color: widget.tileActive(modelData.key) ? Theme.colors.onaccent : Theme.colors.icon
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.label
                            color: widget.tileActive(modelData.key) ? Theme.colors.onaccent : Theme.colors.textSecondary
                            font.family: Theme.typography.family
                            font.pixelSize: Theme.typography.caption
                            font.weight: Theme.typography.weightMedium
                        }
                    }
                    MouseArea {
                        id: tileMouse
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: widget.toggleTile(modelData.key)
                    }
                    Behavior on scale {
                        NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                    }
                }
            }
        }
    
}
