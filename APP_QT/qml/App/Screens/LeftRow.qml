import QtQuick 2.12
import QtQuick.Layouts 1.3
import QtQuick.Controls 2.5
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

RowLayout {

        property var owner
        id: lrow
        property url icon
        property string label
        property bool active: false
        property color accent: Theme.colors.accent
        signal toggled(bool checked)
        spacing: 18

        IconButton {
            iconSource: lrow.icon
            checked: lrow.active
            accentColor: lrow.accent
            onToggled: function(c) { lrow.toggled(c) }
        }
        Text {
            text: lrow.label
            color: Theme.colors.textPrimary
            font.family: Theme.typography.family
            font.pixelSize: 16
            font.weight: Font.DemiBold
        }
    
}
