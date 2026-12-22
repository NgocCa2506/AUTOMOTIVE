// LockMenu.qml  (phase 9)
// Opened by the lock icon of the vehicle page. Entries from updateCenter.lockMenu() (src/core/UpdateText):
//   running: Khóa / Mở cửa, Tắt máy, Cập nhật và tắt máy*, Cập nhật và khởi động lại*
//   stopped: Khởi động xe (+ update entries if an update is ready)
//   * battery < 30 %: shown disabled with "Pin yếu – không thể cập nhật"
// Power / update entries ask "Có / Không" first. Qt 5.12 compatible.

import QtQuick 2.12
import QtQuick.Controls 2.5
import App.Theme 1.0

Popup {
    id: menu
    property var lockedNow: false              // centralLock state (for the label)
    signal toggleLock()

    property var m: ({})
    property string pending: ""                // action waiting for "Có"
    property string pendingText: ""

    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    padding: 16
    width: Math.min(parent ? parent.width * 0.8 : 360, 380)
    x: parent ? (parent.width - width) / 2 : 0
    y: parent ? (parent.height - height) / 2 : 0
    onOpened: { m = updateCenter.lockMenu(); pending = "" }

    Connections {
        target: updateCenter
        onChanged: if (menu.opened) menu.m = updateCenter.lockMenu()
    }

    background: Rectangle {
        radius: 18
        color: Theme.dark ? "#1E1E22" : "#FFFFFF"
        border.color: Theme.dark ? "#3a3a3a" : "#D0D0DC"
    }

    function ask(action, text) { pending = action; pendingText = text }
    function confirm() {
        var a = pending
        pending = ""
        if (a === "lock") { toggleLock(); close(); return }
        updateCenter.powerAction(a)
        close()
    }

    contentItem: Column {
        spacing: 10

        Text {
            text: menu.pending.length ? "Xác nhận" : "Xe"
            color: Theme.colors.textPrimary
            font.family: Theme.typography.family
            font.pixelSize: 20
            font.bold: true
        }

        // ---------------- confirmation ("Có / Không")
        Column {
            visible: menu.pending.length > 0
            width: parent.width
            spacing: 12
            Text {
                width: parent.width
                text: menu.pendingText
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: 15
                wrapMode: Text.WordWrap
            }
            Row {
                spacing: 10
                MenuButton { text: "Có"; accent: "#4EB93D"; onClicked: menu.confirm() }
                MenuButton { text: "Không"; accent: "#777777"; onClicked: menu.pending = "" }
            }
        }

        // ---------------- entries
        Column {
            visible: menu.pending.length === 0
            width: parent.width
            spacing: 8
            MenuButton {
                visible: !!menu.m.lock
                width: parent.width
                text: menu.lockedNow ? "Mở khóa cửa" : "Khóa cửa"
                onClicked: { menu.toggleLock(); menu.close() }
            }
            MenuButton {
                visible: !!menu.m.start
                width: parent.width
                text: "Khởi động xe"
                accent: "#4EB93D"
                onClicked: { updateCenter.powerAction("start"); menu.close() }
            }
            MenuButton {
                visible: !!menu.m.powerOff
                width: parent.width
                text: "Tắt máy"
                onClicked: menu.ask("off", "Tắt máy và ngắt nguồn các ECU?")
            }
            MenuButton {
                visible: !!menu.m.updateOff
                enabled: !menu.m.updatesDisabled
                width: parent.width
                text: "Cập nhật và tắt máy"
                accent: "#00A3FF"
                onClicked: menu.ask("updateOff", "Cài bản cập nhật đã tải rồi tắt máy? Không thể hủy giữa chừng. Nếu lỗi, xe tự khôi phục phiên bản cũ.")
            }
            MenuButton {
                visible: !!menu.m.updateRestart
                enabled: !menu.m.updatesDisabled
                width: parent.width
                text: "Cập nhật và khởi động lại"
                accent: "#00A3FF"
                onClicked: menu.ask("updateRestart", "Cài bản cập nhật rồi khởi động lại toàn bộ hệ thống (ECU, gateway và ứng dụng)?")
            }
            Text {
                visible: (menu.m.note || "").length > 0 || updateCenter.actionMessage.length > 0
                width: parent.width
                text: updateCenter.actionMessage.length > 0 ? updateCenter.actionMessage : (menu.m.note || "")
                color: "#FF5A5A"
                font.family: Theme.typography.family
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
        }
    }
}
