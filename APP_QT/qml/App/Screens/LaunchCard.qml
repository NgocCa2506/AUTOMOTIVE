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
        property url icon
        property string title
        property string subtitle
        property int targetIndex: 0
        property color accent: Theme.colors.accent
        padding: 18

        background: Surface {
            radius: Theme.metrics.cardRadius
            color: Theme.colors.tile
            neomorph: true
            pressed: launchMouse.pressed
        }

        contentItem: RowLayout {
            spacing: 18

            AppIcon {
                Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                source: card.icon
                size: 34
                color: card.accent
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                spacing: 3

                Text {
                    text: card.title
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.subtitle
                    font.weight: Theme.typography.weightBold
                }

                Text {
                    text: card.subtitle
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.caption
                    wrapMode: Text.WordWrap
                }
            }
        }

        MouseArea {
            id: launchMouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: owner.controller.navIndex = card.targetIndex
        }
    
}
