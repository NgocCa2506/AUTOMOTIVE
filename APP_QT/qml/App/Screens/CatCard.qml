import QtQuick 2.12
import QtQuick.Layouts 1.3
import QtQuick.Controls 2.5
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: c
        property string title
        property string subtitle
        property url art
        property color fg: Theme.colors.textPrimary
        signal clicked()

        width: 182
        height: 220
        radius: Theme.metrics.cardRadius
        elevated: true

        Text {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 22
            text: c.title
            color: c.fg
            font.family: Theme.typography.family
            font.pixelSize: 23
            font.weight: Theme.typography.weightBold
        }
        Text {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.topMargin: 54
            anchors.leftMargin: 22
            text: c.subtitle
            color: c.fg
            opacity: 0.66
            font.family: Theme.typography.family
            font.pixelSize: Theme.typography.caption
        }
        Image {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 20
            width: 78; height: 78
            source: c.art
            fillMode: Image.PreserveAspectFit
            smooth: true; mipmap: true
        }
        MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: c.clicked() }
    
}
