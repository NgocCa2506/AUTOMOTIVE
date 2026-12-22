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

    function noticeIcon(name) {
        switch (name) {
        case "battery": return Icons.battery
        case "person": return Icons.person
        case "lock": return Icons.lock
        case "info": return Icons.info
        default: return Icons.warning
        }
    }

    function noticeAccent(name) {
        switch (name) {
        case "danger": return Theme.colors.danger
        case "success": return Theme.colors.success
        case "muted": return Theme.colors.iconMuted
        default: return Theme.colors.accent
        }
    }



    contentItem: Flickable {
        clip: true
        anchors.fill: parent
        contentWidth: column.width
        contentHeight: column.height

        Control {
            width: page.width
            padding: 30
            topPadding: 20
            bottomPadding: 20

            contentItem: ColumnLayout {
                id: column
                spacing: Theme.metrics.spacing

                Text { text: "Notifications"; Layout.fillWidth: true;  color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 30; font.weight: Theme.typography.weightBold }

                // Phase 8: vehicle notifications from the ESP32 (same list as the card on the vehicle page).
                Text {
                    Layout.fillWidth: true
                    text: !notificationCenter.linked ? "Xe — Không kết nối với xe"
                          : "Xe — " + notificationCenter.count + " thông báo, " + notificationCenter.unreadCount + " chưa đọc"
                    color: notificationCenter.linked ? Theme.colors.textSecondary : Theme.colors.danger
                    font.family: Theme.typography.family
                    font.pixelSize: 18
                    font.weight: Theme.typography.weightBold
                }
                Repeater {
                    model: notificationCenter.items
                    delegate: Notice {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 92
                        icon: modelData.kind === "battery" ? Icons.battery : (modelData.kind === "ecu" ? Icons.info : Icons.warning)
                        title: (modelData.read ? "" : "● ") + modelData.title
                        body: modelData.subtitle
                        time: modelData.timeText
                        accent: modelData.severity === "error" ? Theme.colors.danger
                              : (modelData.severity === "warning" ? "#FFB800"
                              : (modelData.severity === "ok" ? Theme.colors.success : Theme.colors.iconMuted))
                        MouseArea { anchors.fill: parent; onClicked: notificationCenter.markRead(modelData.id) }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: "Khác (dữ liệu mẫu của giao diện)"
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: 18
                    font.weight: Theme.typography.weightBold
                }

                Repeater {
                    model: page.controller.notifications
                    delegate: Notice {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 92
                        icon: page.noticeIcon(modelData.icon)
                        title: modelData.title
                        body: modelData.body
                        time: modelData.time
                        accent: page.noticeAccent(modelData.accent)
                    }
                }

                Item {
                    Layout.preferredHeight: 20
                }
            }
        }
    }
}
