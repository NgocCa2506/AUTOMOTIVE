import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: widget
        property SystemController controller

        width: parent ? parent.width : owner.homeWidgetWidth
        height: parent ? parent.height : owner.homeWidgetHeight
        radius: Theme.metrics.cardRadius
        color: Theme.colors.mediaBackground
        neomorph: true
        clip: false

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: widget.controller.navIndex = 1
        }

        Item {
            anchors.fill: parent

            Rectangle {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                width: parent.width * 0.48
                radius: widget.radius
                color: Theme.colors.mediaGlow
                opacity: 0.46
            }

            Rectangle {
                id: albumArt
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.rightMargin: 26
                width: 142
                height: 142
                radius: 20
                color: "#081120"

                Repeater {
                    model: [100, 86, 72]
                    delegate: Rectangle {
                        anchors.centerIn: parent
                        width: modelData
                        height: modelData
                        radius: width / 2
                        color: "transparent"
                        border.width: 2
                        border.color: "#162D56"
                        opacity: 0.8
                    }
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 66
                    height: 66
                    radius: 33
                    color: "#087DB3"
                    opacity: 0.95
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 16
                    height: 16
                    radius: 8
                    color: "#081120"
                }
                Rectangle {
                    anchors.centerIn: parent
                    width: 5
                    height: 5
                    radius: 2.5
                    color: "#69D6F5"
                }
            }

            Column {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 30
                anchors.topMargin: 30
                spacing: 8
                Text {
                    text: widget.controller.trackTitle
                    color: Theme.colors.mediaText
                    font.family: Theme.typography.family
                    font.pixelSize: 34
                    font.weight: Theme.typography.weightMedium
                }
                Text {
                    text: widget.controller.trackArtist
                    color: Theme.colors.mediaSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: 22
                }
            }

            Rectangle {
                id: musicTrack
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 30
                anchors.rightMargin: 30
                anchors.bottom: controls.top
                anchors.bottomMargin: 28
                height: 4
                radius: 2
                color: Theme.colors.mediaTrack
                Rectangle {
                    width: parent.width * widget.controller.trackProgress
                    height: parent.height
                    radius: parent.radius
                    color: Theme.colors.mediaText
                }
                Rectangle {
                    width: 10
                    height: 10
                    radius: 5
                    x: parent.width * widget.controller.trackProgress - width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    color: Theme.colors.mediaText
                }
            }

            Row {
                id: controls
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                anchors.leftMargin: 30
                anchors.bottomMargin: 30
                spacing: 28
                Item {
                    width: 40; height: 40
                    AppIcon { anchors.centerIn: parent; source: Icons.previous; size: 32; color: Theme.colors.mediaText }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: mediaControls.previousTrack()
                    }
                }
                Item {
                    width: 44; height: 44
                    AppIcon { anchors.centerIn: parent; source: widget.controller.playing ? Icons.pause : Icons.play; size: 38; color: Theme.colors.mediaText }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: mediaControls.playPause()
                    }
                }
                Item {
                    width: 40; height: 40
                    AppIcon { anchors.centerIn: parent; source: Icons.next; size: 32; color: Theme.colors.mediaText }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: mediaControls.nextTrack()
                    }
                }
            }

            Text {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.rightMargin: 30
                anchors.bottomMargin: 34
                text: widget.controller.trackElapsed + " / " + widget.controller.trackDuration
                color: Theme.colors.mediaSecondary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.caption
            }
        }
    
}
