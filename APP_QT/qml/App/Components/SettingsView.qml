// SettingsView.qml
// A real-HMI style settings panel: brightness/volume sliders, a grid of
// switches, and value rows. Used as the "Setting" tab of the Control screen.
//
// Each row has an explicit height (Surface has no implicit size), and a trailing
// spacer absorbs extra vertical space so rows never stretch or overlap.

import QtQuick 2.12
import QtQuick.Layouts 1.3
import QtQuick.Controls 2.5
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {
    id: view
    property SystemController controller

    // ---- Inline row types (no Layout.* here — set at each usage) ----------








    // ---- Layout -----------------------------------------------------------
    contentItem: Flickable {
        anchors.fill: parent
        contentWidth: view.width
        contentHeight: layout.height
        clip: true

        Control {
            id: settingsContent
            width: view.width
            leftPadding: 30
            rightPadding: 30
            topPadding: 5
            readonly property int tileGap: Theme.metrics.spacing
            readonly property int tileWidth: Math.floor((availableWidth - tileGap) / 2)

            contentItem: ColumnLayout {
                id: layout
                spacing: 16
                width: settingsContent.availableWidth

                // sliders
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 112
                    spacing: settingsContent.tileGap

                    SliderCard { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.fillHeight: true
                        icon: Icons.brightness; label: "Display brightness"
                        fill: Theme.colors.accent; handleIcon: Icons.brightness
                        value: view.controller.brightness
                        onMoved: function(v) { quickControls.brightness = v }
                    }

                    SliderCard { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.fillHeight: true
                        icon: Icons.volume; label: "Volume"
                        fill: Theme.colors.success; handleIcon: Icons.volume
                        value: view.controller.volume
                        onMoved: function(v) { quickControls.volume = v }
                    }
                }

                // Phase 7: tire pressure colour thresholds (stored in the ESP32 with all settings).
                // red below "Red <", yellow below "Yellow <", otherwise normal. Range 80..110 kPa.
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 112
                    spacing: settingsContent.tileGap

                    SliderCard { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.fillHeight: true
                        icon: Icons.warning; label: "Lốp đỏ < " + vehicleData.tireRedKpa.toFixed(0) + " kPa"
                        fill: "#CB2020"; handleIcon: Icons.warning
                        value: (vehicleData.tireRedKpa - 80) / 30
                        onMoved: function(v) { vehicleData.tireRedKpa = Math.round(80 + v * 30) }
                    }

                    SliderCard { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.fillHeight: true
                        icon: Icons.warning; label: "Lốp vàng < " + vehicleData.tireYellowKpa.toFixed(0) + " kPa"
                        fill: "#FFB800"; handleIcon: Icons.warning
                        value: (vehicleData.tireYellowKpa - 80) / 30
                        onMoved: function(v) { vehicleData.tireYellowKpa = Math.round(80 + v * 30) }
                    }
                }

                WidgetPicker { owner: view;
                    Layout.fillWidth: true
                    Layout.preferredHeight: 66
                    value: view.controller.homeWidget
                }

                // switches
                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    rowSpacing: 16
                    columnSpacing: settingsContent.tileGap

                    SwitchRow { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.preferredHeight: 58
                        icon: Theme.dark ? Icons.moon : Icons.sun
                        label: "Dark theme"
                        value: view.controller.darkTheme
                        onToggled: function(c) {
                            Theme.dark = c
                            appBackend.darkTheme = c
                        }
                    }
                    SwitchRow { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.preferredHeight: 58
                        icon: Icons.wRain
                        label: "Weather texture"
                        value: view.controller.textureEnabled
                        onToggled: function(c) { appBackend.textureEnabled = c }
                    }
                    SwitchRow { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.preferredHeight: 58
                        icon: Icons.hotspot; label: "Wi-Fi"
                        value: view.controller.wifiOn
                        onToggled: function(c) { appBackend.wifiOn = c }
                    }
                    SwitchRow { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.preferredHeight: 58
                        icon: Icons.lock; label: "Auto lock"
                        value: view.controller.autoLock
                        onToggled: function(c) { appBackend.autoLock = c }
                    }
                    SwitchRow { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.preferredHeight: 58
                        icon: Icons.shield; label: "Driver assist"
                        value: view.controller.driverAssist
                        onToggled: function(c) { appBackend.driverAssist = c }
                    }
                    SwitchRow { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.preferredHeight: 58
                        icon: Icons.leaf; label: "Eco mode"
                        value: view.controller.ecoMode
                        onToggled: function(c) { appBackend.ecoMode = c }
                    }
                }

                // value rows
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 66
                    spacing: settingsContent.tileGap

                    ValueRow { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.fillHeight: true
                        icon: Icons.globe; label: "Language"; value: view.controller.language
                    }

                    ValueRow { owner: view;
                        Layout.preferredWidth: settingsContent.tileWidth
                        Layout.minimumWidth: settingsContent.tileWidth
                        Layout.maximumWidth: settingsContent.tileWidth
                        Layout.fillHeight: true
                        icon: Icons.ruler; label: "Units"; value: view.controller.units
                    }
                }

                // absorb remaining space so rows stay top-aligned
                Item { Layout.fillWidth: true; Layout.preferredHeight: 20 }
            }
        }
    }
}
