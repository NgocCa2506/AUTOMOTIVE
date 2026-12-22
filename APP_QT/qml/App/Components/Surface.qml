import QtQuick 2.12
import QtQuick.Controls 2.5
import App.Theme 1.0

Control {
    id: root

    property color color: Theme.colors.surface
    property real radius: Theme.metrics.tileRadius
    property real topleftradius: radius
    property real bottomleftradius: radius
    property real toprightradius: radius
    property real bottomrightradius: radius
    property bool neomorph: false
    property real depth: Theme.metrics.neoDepth
    property real blur: Theme.metrics.neoBlur
    property bool pressed: false
    property bool elevated: false
    property color shadowColor: Theme.colors.shadow
    property real shadowBlur: 0.7
    property real shadowOffset: 8

    default property alias content: contentItem.data
    property real _depth: pressed ? depth * 0.35 : depth

    // Qt 5.12-safe soft elevation: offset translucent panels instead of
    // Qt 5.12-compatible layered shadows. This keeps the UI visually layered while
    // avoiding unavailable Qt 6 APIs.
    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: root.elevated ? root.shadowOffset * 0.35 : root.neomorph ? root._depth * 0.55 : 0
        anchors.topMargin: root.elevated ? root.shadowOffset * 0.45 : root.neomorph ? root._depth * 0.55 : 0
        anchors.rightMargin: root.elevated ? -root.shadowOffset * 0.35 : root.neomorph ? -root._depth * 0.55 : 0
        anchors.bottomMargin: root.elevated ? -root.shadowOffset * 0.45 : root.neomorph ? -root._depth * 0.55 : 0
        radius: root.radius
        color: root.neomorph ? Theme.colors.shadowDark : root.shadowColor
        opacity: root.neomorph ? (Theme.dark ? 0.35 : 0.28) : 0.22
        z: -1
    }

    Rectangle {
        id: bg
        anchors.fill: parent
        radius: root.radius
        color: root.color
        border.width: root.neomorph ? 1 : 0
        border.color: root.neomorph ? (Theme.dark ? Qt.rgba(1,1,1,0.035) : Qt.rgba(1,1,1,0.55)) : "transparent"
        Behavior on color {
            ColorAnimation { duration: Theme.motion.normal; easing.type: Easing.OutCubic }
        }
    }

    Item {
        id: contentItem
        anchors.fill: parent
    }

    Behavior on _depth {
        NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
    }
}
