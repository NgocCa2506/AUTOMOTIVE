// VehicleNotifications.qml  (phase 8)
// Notification card content of the vehicle page: summary -> list -> detail (like a phone app).
// Data: context property "notifications" (src/notificationcontroller.*), kept in the ESP32 (10 items, read / unread).
// Qt 5.12 compatible (no inline components, no nullish operators).

import QtQuick 2.12
import QtQuick.Controls 2.5
import App.Theme 1.0
import App.Icons 1.0

Item {
    id: root

    property color innerBg: Theme.dark ? "#1b1b1b" : "#F4F4F8"
    property color innerBorder: Theme.dark ? "#3a3a3a" : "#D0D0DC"
    property color dividerColor: Theme.dark ? "#252525" : "#E5E5EE"

    // "summary" | "list" | "detail"
    property string mode: "summary"
    property int detailId: -1
    property bool confirmClear: false
    property string confirmOffer: ""          // phase 9: "accept" | "reject" waiting for "Có / Không"
    readonly property bool expanded: mode !== "summary"
    // notificationCenter.items in the expression = re-evaluate when the list changes
    readonly property var detailItem: (detailId >= 0 && notificationCenter.items) ? notificationCenter.item(detailId) : ({})
    readonly property real fs: Math.max(9, Math.min(15, width * 0.045))

    function closeAll() { mode = "summary"; detailId = -1; confirmClear = false; confirmOffer = "" }
    function openList() { mode = "list"; detailId = -1; confirmClear = false; confirmOffer = "" }
    function openDetail(id) {
        detailId = id
        confirmClear = false
        confirmOffer = ""
        mode = "detail"
        notificationCenter.markRead(id)
    }
    function sevColor(sev) {
        switch (sev) {
        case "error": return "#FF3B30"
        case "warning": return "#FFB800"
        case "ok": return "#4EB93D"
        default: return Theme.colors.textSecondary
        }
    }

    // The item shown in the detail page disappeared (cleared / deleted / dropped): back to the list.
    Connections {
        target: notificationCenter
        onChanged: {
            if (root.mode === "detail" && notificationCenter.item(root.detailId).id === undefined)
                root.openList()
        }
    }

    // ================================================================ SUMMARY
    Column {
        visible: root.mode === "summary"
        anchors.fill: parent
        spacing: Math.max(2, Math.min(6, root.height * 0.03))

        Row {
            width: parent.width
            height: Math.max(20, Math.min(26, root.height * 0.17))
            spacing: 8
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "Thông báo"
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Math.max(13, Math.min(22, root.width * 0.065))
                font.bold: true
            }
            Rectangle {
                visible: notificationCenter.linked && notificationCenter.unreadCount > 0
                anchors.verticalCenter: parent.verticalCenter
                height: Math.max(16, parent.height * 0.75)
                width: Math.max(height, badgeText.implicitWidth + 10)
                radius: height / 2
                color: "#CB2020"
                Text {
                    id: badgeText
                    anchors.centerIn: parent
                    text: notificationCenter.unreadCount
                    color: "#FFFFFF"
                    font.pixelSize: parent.height * 0.62
                    font.bold: true
                }
            }
        }

        // newest item (or "not connected" / "no notification")
        Item {
            width: parent.width
            height: Math.max(22, Math.min(30, root.height * 0.18))
            readonly property var topItem: notificationCenter.count > 0 ? notificationCenter.items[0] : null
            Row {
                anchors.fill: parent
                spacing: Math.max(6, Math.min(10, parent.width * 0.025))
                AppIcon {
                    id: topIcon
                    anchors.verticalCenter: parent.verticalCenter
                    size: Math.max(17, Math.min(26, parent.height * 0.82))
                    source: Icons.warning
                    color: !notificationCenter.linked ? "#CB2020" : (parent.parent.topItem ? root.sevColor(parent.parent.topItem.severity) : Theme.colors.textSecondary)
                }
                Text {
                    width: parent.width - topIcon.width - parent.spacing
                    height: parent.height
                    text: !notificationCenter.linked ? "Không kết nối với xe"
                                                : (parent.parent.topItem ? parent.parent.topItem.title : "Không có thông báo")
                    color: !notificationCenter.linked ? "#CB2020" : (parent.parent.topItem ? root.sevColor(parent.parent.topItem.severity) : Theme.colors.textPrimary)
                    font.family: Theme.typography.family
                    font.pixelSize: Math.max(10, Math.min(18, root.width * 0.050))
                    font.bold: true
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
            }
            MouseArea {
                anchors.fill: parent
                enabled: notificationCenter.linked && notificationCenter.count > 0
                cursorShape: Qt.PointingHandCursor
                onClicked: root.openDetail(parent.topItem.id)
            }
        }

        Text {
            width: parent.width
            height: Math.max(18, Math.min(22, root.height * 0.13))
            text: !notificationCenter.linked ? "Cắm cáp USB của ESP32 để nhận dữ liệu xe"
                  : (notificationCenter.count > 0 ? notificationCenter.items[0].subtitle + " · " + notificationCenter.items[0].timeText : "Xe hoạt động bình thường")
            color: Theme.colors.textPrimary
            font.family: Theme.typography.family
            font.pixelSize: Math.max(9, Math.min(14, root.width * 0.040))
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        Text {
            visible: notificationCenter.linked && notificationCenter.count > 0
            width: parent.width
            height: Math.max(20, Math.min(24, root.height * 0.14))
            text: "Xem tất cả (" + notificationCenter.count + ")"
            color: Theme.colors.textPrimary
            font.family: Theme.typography.family
            font.pixelSize: Math.max(10, Math.min(17, root.width * 0.050))
            font.bold: true
            font.underline: true
            verticalAlignment: Text.AlignVCenter
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.openList() }
        }
    }

    // ================================================================ LIST
    Item {
        visible: root.mode === "list"
        anchors.fill: parent

        Text {
            id: listBack
            anchors.left: parent.left
            anchors.top: parent.top
            width: Math.max(22, Math.min(30, parent.width * 0.08))
            height: width
            text: "‹"
            color: Theme.colors.textPrimary
            font.pixelSize: width * 1.05
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.closeAll() }
        }
        Text {
            anchors.left: listBack.right
            anchors.leftMargin: 8
            anchors.right: readAll.left
            anchors.verticalCenter: listBack.verticalCenter
            text: "Thông báo" + (notificationCenter.unreadCount > 0 ? " (" + notificationCenter.unreadCount + " chưa đọc)" : "")
            color: Theme.colors.textSecondary
            font.family: Theme.typography.family
            font.pixelSize: Math.max(12, Math.min(20, parent.width * 0.058))
            font.bold: true
            elide: Text.ElideRight
        }
        Text {
            id: readAll
            visible: notificationCenter.unreadCount > 0
            anchors.right: parent.right
            anchors.verticalCenter: listBack.verticalCenter
            text: "Đọc hết"
            color: Theme.colors.accent
            font.family: Theme.typography.family
            font.pixelSize: root.fs
            font.underline: true
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: notificationCenter.markAllRead() }
        }

        ListView {
            id: list
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: listBack.bottom
            anchors.topMargin: 6
            anchors.bottom: parent.bottom
            clip: true
            spacing: 6
            model: notificationCenter.items
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            delegate: Rectangle {
                width: list.width
                height: Math.max(44, Math.min(62, root.height * 0.30))
                radius: 10
                color: root.innerBg
                border.width: 1
                border.color: modelData.read ? root.innerBorder : root.sevColor(modelData.severity)

                Rectangle {                           // unread dot
                    visible: !modelData.read
                    anchors.left: parent.left
                    anchors.leftMargin: 6
                    anchors.verticalCenter: parent.verticalCenter
                    width: 8; height: 8; radius: 4
                    color: "#00A3FF"
                }
                AppIcon {
                    id: rowIcon
                    anchors.left: parent.left
                    anchors.leftMargin: 18
                    anchors.verticalCenter: parent.verticalCenter
                    size: Math.max(16, Math.min(24, parent.height * 0.42))
                    source: Icons.warning
                    color: root.sevColor(modelData.severity)
                }
                Column {
                    anchors.left: rowIcon.right
                    anchors.leftMargin: 8
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 1
                    Text {
                        width: parent.width
                        text: modelData.title
                        color: modelData.active ? root.sevColor(modelData.severity) : Theme.colors.textPrimary
                        font.family: Theme.typography.family
                        font.pixelSize: root.fs
                        font.bold: !modelData.read
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: modelData.subtitle + " · " + modelData.timeText
                        color: Theme.colors.textSecondary
                        font.family: Theme.typography.family
                        font.pixelSize: Math.max(8, root.fs - 3)
                        elide: Text.ElideRight
                    }
                }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.openDetail(modelData.id) }
            }
        }
        Text {
            visible: notificationCenter.count === 0
            anchors.centerIn: parent
            text: notificationCenter.linked ? "Không có thông báo" : "Không kết nối với xe"
            color: Theme.colors.textSecondary
            font.family: Theme.typography.family
            font.pixelSize: root.fs
        }
    }

    // ================================================================ DETAIL
    Item {
        visible: root.mode === "detail"
        anchors.fill: parent

        Text {
            id: detailBack
            anchors.left: parent.left
            anchors.top: parent.top
            width: Math.max(22, Math.min(30, parent.width * 0.08))
            height: width
            text: "‹"
            color: Theme.colors.textPrimary
            font.pixelSize: width * 1.05
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.openList() }
        }
        Text {
            id: detailTitle
            anchors.left: detailBack.right
            anchors.leftMargin: 8
            anchors.right: detailClose.left
            anchors.verticalCenter: detailBack.verticalCenter
            text: root.detailItem.title !== undefined ? root.detailItem.title : ""
            color: root.detailItem.severity !== undefined ? root.sevColor(root.detailItem.severity) : Theme.colors.textPrimary
            font.family: Theme.typography.family
            font.pixelSize: Math.max(12, Math.min(19, parent.width * 0.056))
            font.bold: true
            elide: Text.ElideRight
        }
        Text {
            id: detailClose
            anchors.right: parent.right
            anchors.verticalCenter: detailBack.verticalCenter
            width: Math.max(18, Math.min(24, parent.width * 0.07))
            text: "×"
            color: Theme.colors.textPrimary
            font.pixelSize: width * 0.9
            horizontalAlignment: Text.AlignHCenter
            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.closeAll() }
        }
        Rectangle {
            id: detailLine
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: detailBack.bottom
            anchors.topMargin: 4
            height: 2
            color: root.dividerColor
        }

        Flickable {
            id: detailFlick
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: detailLine.bottom
            anchors.topMargin: 6
            anchors.bottom: actionRow.top
            anchors.bottomMargin: 4
            clip: true
            contentHeight: detailCol.height
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
            Column {
                id: detailCol
                width: detailFlick.width
                spacing: Math.max(3, root.height * 0.015)
                Repeater {
                    model: (root.detailId >= 0 && notificationCenter.items) ? notificationCenter.detailRows(root.detailId) : []
                    delegate: Row {
                        width: detailCol.width
                        spacing: 6
                        Text {
                            width: parent.width * 0.34
                            text: modelData.label
                            color: Theme.colors.textSecondary
                            font.family: Theme.typography.family
                            font.pixelSize: Math.max(8, root.fs - 2)
                            wrapMode: Text.WordWrap
                        }
                        Text {
                            width: parent.width * 0.66 - 6
                            text: modelData.value
                            color: modelData.color.length > 0 ? modelData.color : Theme.colors.textPrimary
                            font.family: Theme.typography.family
                            font.pixelSize: Math.max(8, root.fs - 2)
                            font.bold: modelData.color.length > 0
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }

        // Phase 9: update offer -> "Chấp nhận" / "Từ chối" (+ "Tải lại"), both ask "Có / Không"
        Item {
            id: offerRow
            visible: root.detailItem.kind === "update"
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: actionRow.height
            z: 2
            readonly property var acts: (visible && updateCenter.anyReady !== undefined && notificationCenter.items)
                                        ? updateCenter.offerActions(root.detailItem.ecu) : ({})
            Row {
                visible: root.confirmOffer.length === 0
                anchors.fill: parent
                spacing: 8
                MenuButton {
                    visible: !!offerRow.acts.accept
                    height: parent.height; text: "Chấp nhận"; accent: "#4EB93D"
                    onClicked: root.confirmOffer = "accept"
                }
                MenuButton {
                    visible: !!offerRow.acts.reject
                    height: parent.height; text: "Từ chối"; accent: "#FF5A5A"
                    onClicked: root.confirmOffer = "reject"
                }
                MenuButton {
                    visible: !!offerRow.acts.retry
                    height: parent.height; text: "Tải lại"; accent: "#00A3FF"
                    onClicked: updateCenter.retry(root.detailItem.ecu)
                }
                Text {
                    visible: !offerRow.acts.accept && !offerRow.acts.reject
                    height: parent.height
                    text: offerRow.acts.state || ""
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Math.max(8, root.fs - 3)
                    verticalAlignment: Text.AlignVCenter
                }
            }
            Row {
                visible: root.confirmOffer.length > 0
                anchors.fill: parent
                spacing: 8
                Text {
                    height: parent.height
                    width: parent.width - 2 * (Math.max(70, parent.height * 2.4) + 8)
                    text: root.confirmOffer === "accept" ? "Chấp nhận cập nhật MCU" + root.detailItem.ecu + "?"
                                                         : "Từ chối bản cập nhật này?"
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: Math.max(8, root.fs - 2)
                    font.bold: true
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
                MenuButton {
                    width: Math.max(70, parent.height * 2.4); height: parent.height; text: "Có"; accent: "#4EB93D"
                    onClicked: {
                        if (root.confirmOffer === "accept") updateCenter.accept(root.detailItem.ecu)
                        else updateCenter.reject(root.detailItem.ecu)
                        root.confirmOffer = ""
                    }
                }
                MenuButton {
                    width: Math.max(70, parent.height * 2.4); height: parent.height; text: "Không"; accent: "#777777"
                    onClicked: root.confirmOffer = ""
                }
            }
        }

        // DTC: "Xóa lỗi MCUx" (UDS 14, asks once more), other kinds: "Xóa thông báo"
        Row {
            id: actionRow
            visible: root.detailItem.kind !== "update"
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: Math.max(24, Math.min(32, root.height * 0.17))
            spacing: 8
            Rectangle {
                width: Math.min(parent.width * 0.62, actionText.implicitWidth + 24)
                height: parent.height
                radius: height / 2
                color: root.confirmClear ? "#CB2020" : "transparent"
                border.width: 1
                border.color: "#CB2020"
                opacity: notificationCenter.clearing ? 0.4 : 1.0
                Text {
                    id: actionText
                    anchors.centerIn: parent
                    text: root.detailItem.kind === "dtc"
                          ? (root.confirmClear ? "Bấm lần nữa để xóa" : "Xóa lỗi MCU" + root.detailItem.ecu)
                          : "Xóa thông báo"
                    color: root.confirmClear ? "#FFFFFF" : "#FF5A5A"
                    font.family: Theme.typography.family
                    font.pixelSize: Math.max(9, root.fs - 2)
                    font.bold: true
                }
                MouseArea {
                    anchors.fill: parent
                    enabled: !notificationCenter.clearing && notificationCenter.linked
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (root.detailItem.kind !== "dtc") {
                            notificationCenter.remove(root.detailId)
                        } else if (!root.confirmClear) {
                            root.confirmClear = true
                        } else {
                            root.confirmClear = false
                            notificationCenter.clearDtc(root.detailItem.ecu)
                        }
                    }
                }
            }
            Text {
                width: parent.width - parent.children[0].width - parent.spacing
                height: parent.height
                text: notificationCenter.actionMessage
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Math.max(8, root.fs - 3)
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
        }
    }
}
