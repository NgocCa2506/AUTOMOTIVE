import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0

BottonTabButton {

        property var owner
        id: seg
        property string iconsource: ""
        signal activated()

        Layout.fillWidth: true
        Layout.fillHeight: true

        onClicked: seg.activated()

        AppIcon {
            anchors.centerIn: parent
            source: seg.iconsource
            size: 28
            color: Theme.colors.icon
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            acceptedButtons: Qt.NoButton
        }
    
}
