import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {

        property var owner
        id: notice
        property url icon
        property string title
        property string body
        property string time
        property color accent: Theme.colors.accent

        padding: 18

        background: Surface {
            radius: 18
            color: Theme.colors.tile
            neomorph: true
        }

        contentItem: RowLayout {
            spacing: 18

            AppIcon {
                Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                source: notice.icon
                size: 34
                color: notice.accent
            }

            ColumnLayout {
                Layout.alignment: Qt.AlignVCenter
                spacing: 3
                Text { text: notice.title; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.subtitle; font.weight: Theme.typography.weightBold }
                Text { text: notice.body; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption; wrapMode: Text.WordWrap }
            }

            Item { Layout.fillWidth: true }

            Text {
                Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                text: notice.time
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.caption
            }
        }
    
}
