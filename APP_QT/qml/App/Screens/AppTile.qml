import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {

        property var owner
        id: tile
        property url icon
        property string title
        property string subtitle
        property color accent: Theme.colors.accent
        property bool available: owner.controller.parkedAllowed

        padding: 18

        background: Surface {
            radius: Theme.metrics.cardRadius
            color: tile.available ? Theme.colors.tile : Theme.colors.surfaceVariant
            neomorph: true
        }

        contentItem: ColumnLayout {
            spacing: 10

            AppIcon {
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
                source: tile.icon
                size: 42
                color: tile.available ? tile.accent : Theme.colors.iconMuted
            }

            Item { Layout.fillHeight: true }

            Text {
                Layout.fillWidth: true
                text: tile.title
                color: tile.available ? Theme.colors.textPrimary : Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.subtitle
                font.weight: Theme.typography.weightBold
                elide: Text.ElideRight
            }

            Text {
                Layout.fillWidth: true
                text: tile.available ? tile.subtitle : "Locked while driving"
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.caption
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
        }
    
}
