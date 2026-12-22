import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

ColumnLayout {

        property var owner
        id: action
        property url icon
        property string label
        property bool checked: false
        property color accent: Theme.colors.accent
        signal toggled(bool checked)

        spacing: 10

        IconButton {
            Layout.alignment: Qt.AlignHCenter
            diameter: 76
            iconSource: action.icon
            checked: action.checked
            accentColor: action.accent
            onToggled: function(c) { action.toggled(c) }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: action.label
            color: action.checked ? Theme.colors.textPrimary : Theme.colors.textSecondary
            font.family: Theme.typography.family
            font.pixelSize: Theme.typography.caption
            font.weight: action.checked ? Theme.typography.weightMedium : Theme.typography.weightRegular
        }
    
}
