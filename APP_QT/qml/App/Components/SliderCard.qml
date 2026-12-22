import QtQuick 2.12
import QtQuick.Layouts 1.3
import QtQuick.Controls 2.5
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: sc
        property url icon
        property string label
        property real value: 0.5
        property color fill: Theme.colors.accent
        property url handleIcon
        signal moved(real v)

        radius: 20
        neomorph: true
        color: Theme.colors.tile
        leftPadding: 22
        rightPadding: 22
        padding: 14

        contentItem: ColumnLayout {
            spacing: 6

            RowLayout {
                spacing: 12
                AppIcon { source: sc.icon; size: 22; color: Theme.colors.icon }

                Text {
                    Layout.fillWidth: true
                    text: sc.label
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: Theme.typography.subtitle
                    font.weight: Theme.typography.weightMedium
                }
            }

            ValueSlider {
                Layout.fillWidth: true
                value: sc.value
                fillColor: sc.fill
                handleIcon: sc.handleIcon
                onMoved: sc.moved(value)
            }
        }
    
}
