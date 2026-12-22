// UpdateProgressOverlay.qml  (phase 9)
// Covers the whole app while "Cập nhật và tắt máy / khởi động lại" runs (no cancel), then shows
// the result per ECU. Data: updateCenter (powerSeq from the ESP32). Qt 5.12 compatible.

import QtQuick 2.12
import QtQuick.Controls 2.5
import App.Theme 1.0

Rectangle {
    id: ov
    visible: updateCenter.busy || updateCenter.showResults || updateCenter.seqState === "restarting"
    color: "#E6000000"
    z: 1000

    MouseArea { anchors.fill: parent; hoverEnabled: true }      // block every click behind

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width * 0.7, 560)
        height: col.implicitHeight + 48
        radius: 22
        color: Theme.dark ? "#1E1E22" : "#FFFFFF"

        Column {
            id: col
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 24
            spacing: 14

            Text {
                text: updateCenter.seqState === "restarting" ? "Đang khởi động lại hệ thống..."
                    : updateCenter.busy ? "Đang cập nhật phần mềm"
                    : "Kết quả cập nhật"
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: 22
                font.bold: true
            }
            Text {
                visible: updateCenter.busy
                width: parent.width
                text: (updateCenter.seqEcu > 0 ? "MCU" + updateCenter.seqEcu + " · " : "") + updateCenter.seqStepText
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: 16
                wrapMode: Text.WordWrap
            }
            Rectangle {                                          // progress bar
                visible: updateCenter.busy
                width: parent.width
                height: 10
                radius: 5
                color: Theme.dark ? "#333333" : "#E5E5EE"
                Rectangle {
                    width: parent.width * Math.max(0, Math.min(100, updateCenter.seqPercent)) / 100
                    height: parent.height
                    radius: 5
                    color: "#00A3FF"
                }
            }
            Text {
                visible: updateCenter.busy
                width: parent.width
                text: updateCenter.seqMessage + "\nKhông tắt nguồn, không rút cáp. Không thể hủy giữa chừng."
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Repeater {
                model: updateCenter.busy ? [] : updateCenter.results
                delegate: Text {
                    width: col.width
                    text: "MCU" + modelData.ecu + ": " + modelData.text + (modelData.version ? " (v" + modelData.version + ")" : "")
                    color: modelData.ok ? "#4EB93D" : "#FFB800"
                    font.family: Theme.typography.family
                    font.pixelSize: 15
                    wrapMode: Text.WordWrap
                }
            }
            MenuButton {
                visible: !updateCenter.busy && updateCenter.showResults
                text: "Đóng"
                onClicked: updateCenter.dismissResults()
            }
        }
    }
}
