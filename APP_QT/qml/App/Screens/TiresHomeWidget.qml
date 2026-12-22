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
            spacing: 18
            Row {
                spacing: 12
                AppIcon { source: Icons.warning; size: 32; color: Theme.colors.success }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Vehicle Status"
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.subtitle
                    font.weight: Theme.typography.weightBold
                }
            }
            GridLayout {
                width: parent.width
                columns: 2
                rowSpacing: 12
                columnSpacing: 22
                // Phase 7: real tire pressures (kPa) from the ESP32, "--" without data.
                Repeater {
                    model: 4
                    delegate: Text {
                        readonly property var t: vehicleData.tires[index]
                        text: (t && t.valid) ? t.kPa.toFixed(1) + " kPa" : "-- kPa"
                        color: !t || !t.valid ? Theme.colors.textSecondary
                             : (t.fault || t.lowDtc || t.level === "red") ? "#CB2020"
                             : (t.level === "yellow" ? "#FFB800" : Theme.colors.textPrimary)
                        font.family: Theme.typography.family
                        font.pixelSize: 24
                        font.weight: Theme.typography.weightMedium
                    }
                }
            }
            Text {
                text: esp32.connected ? (vehicleData.anyTireFault ? "Lỗi cảm biến lốp" : "Đã kết nối với xe")
                                      : "Không kết nối với xe"
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.caption
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: widget.controller.navIndex = 6
        }
    
}
