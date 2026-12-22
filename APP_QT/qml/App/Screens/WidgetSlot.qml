import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {

        property var owner
        id: slot
        property int slotIndex: 0
        property string widgetKey: "weather"
        property string widgetSize: "small"
        property bool editorOpen: false

        width: parent ? parent.width : owner.homeWidgetWidth
        height: widgetSize === "large" ? owner.homeWidgetHeight : 112
        clip: false

        Loader {
            anchors.fill: parent
            sourceComponent: owner.widgetComponent(slot.widgetKey)
        }

        Rectangle {
            anchors.fill: parent
            radius: Theme.metrics.cardRadius
            color: Theme.colors.surface
            opacity: slot.editorOpen ? 0.88 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: Theme.motion.fast } }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 10
            visible: slot.editorOpen

            Text {
                Layout.fillWidth: true
                text: "Slot " + (slot.slotIndex + 1) + " • " + owner.widgetLabel(slot.widgetKey)
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.subtitle
                font.weight: Theme.typography.weightBold
                elide: Text.ElideRight
            }

            Row {
                spacing: 8
                EditorPill {
                    label: slot.widgetSize === "large" ? "Large" : "Small"
                    onClicked: appBackend.setHomeWidgetSizeAt(slot.slotIndex, slot.widgetSize === "large" ? "small" : "large")
                }
                EditorPill {
                    label: "Up"
                    onClicked: appBackend.reorderHomeWidget(slot.slotIndex, Math.max(0, slot.slotIndex - 1))
                }
                EditorPill {
                    label: "Down"
                    onClicked: appBackend.reorderHomeWidget(slot.slotIndex, Math.min(owner.controller.homeWidgets.length - 1, slot.slotIndex + 1))
                }
            }

            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: widgetPicker.width
                contentHeight: height
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds

                Row {
                    id: widgetPicker
                    height: parent.height
                    spacing: 8
                    Repeater {
                        model: owner.availableWidgets
                        delegate: EditorPill {
                            label: owner.widgetLabel(modelData)
                            onClicked: appBackend.setHomeWidgetAt(slot.slotIndex, modelData)
                        }
                    }
                }
            }
        }
    
}
