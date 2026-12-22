import QtQuick 2.12
import QtGraphicalEffects 1.12
import App.Theme 1.0

Item {
    id: root
    property int size: Theme.metrics.iconSize
    property url source
    property color color: Theme.colors.icon
    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    Image {
        id: maskImage
        anchors.fill: parent
        source: root.source
        fillMode: Image.PreserveAspectFit
        sourceSize.width: root.size * 2
        sourceSize.height: root.size * 2
        smooth: true
        mipmap: true
        visible: false
    }

    Rectangle {
        id: colorSource
        anchors.fill: parent
        color: root.color
        visible: false
    }

    OpacityMask {
        anchors.fill: parent
        source: colorSource
        maskSource: maskImage
        visible: maskImage.status === Image.Ready
    }

    Image {
        anchors.fill: parent
        source: root.source
        fillMode: Image.PreserveAspectFit
        sourceSize.width: root.size * 2
        sourceSize.height: root.size * 2
        smooth: true
        mipmap: true
        opacity: maskImage.status === Image.Ready ? 0.0 : 1.0
    }

    Behavior on color {
        ColorAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
    }
}
