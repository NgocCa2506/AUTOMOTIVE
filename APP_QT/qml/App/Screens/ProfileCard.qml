import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {

        property var owner
        id: card
        property string name
        property string detail
        property bool selected: false
        signal picked()

        padding: 18

        background: Surface {
            radius: Theme.metrics.cardRadius
            color: selected ? Theme.colors.accent : Theme.colors.tile
            neomorph: true
            pressed: mouse.pressed
        }

        contentItem: RowLayout {
            spacing: 16

            AppIcon {
                Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                source: Icons.person
                size: 36
                color: selected ? Theme.colors.onaccent : Theme.colors.icon
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                Text { text: card.name; color: selected ? Theme.colors.onaccent : Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 24; font.weight: Theme.typography.weightBold }
                Text { text: card.detail; color: selected ? Qt.rgba(1,1,1,0.75) : Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
            }

            Item {
                Layout.fillWidth: true
            }
        }

        MouseArea { id: mouse; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: card.picked() }
    
}
