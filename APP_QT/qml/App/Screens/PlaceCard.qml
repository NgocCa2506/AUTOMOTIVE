import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {

        property var owner
        id: place
        property url icon
        property string title
        property string meta
        property color accent: Theme.colors.accent
        signal clicked()

        padding: 18
        background: Surface {
            radius: 18
            color: Theme.colors.tile
            neomorph: true
            pressed: placeMouse.pressed
        }

        contentItem: RowLayout {
            spacing: 10

            AppIcon {
                Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                source: place.icon
                size: 30
                color: place.accent
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                spacing: 1

                Text {
                    text: place.title
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: 17
                    font.weight: Theme.typography.weightMedium
                }
                Text {
                    text: place.meta
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.caption
                }
            }

            Item {
                Layout.fillWidth: true
            }
        }

        MouseArea {
            id: placeMouse
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: place.clicked()
        }
    
}
