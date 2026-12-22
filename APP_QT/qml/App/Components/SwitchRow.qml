import QtQuick 2.12
import QtQuick.Layouts 1.3
import QtQuick.Controls 2.5
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: r
        property url icon
        property string label
        property bool value: false
        signal toggled(bool checked)

        radius: 18
        neomorph: true
        color: Theme.colors.tile
        leftPadding: 22
        rightPadding: 22
        padding: 14

        contentItem: RowLayout {
            spacing: 14

            AppIcon { source: r.icon; size: 22; color: Theme.colors.icon }

            Text {
                Layout.fillWidth: true
                text: r.label
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.subtitle
                font.weight: Theme.typography.weightMedium
            }

            SwitchControl {
                checked: r.value
                onToggled: function(c) { r.toggled(c) }
            }
        }
    
}
