import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Control {
    id: page
    property SystemController controller

    function previewTextureMode() {
        return page.controller.homeTexture === "weather"
                ? page.controller.weatherTexture
                : page.controller.homeTexture
    }









    contentItem: Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: studioLayout.implicitHeight + 28
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Control {
            width: page.width
            padding: 30
            topPadding: 20
            bottomPadding: 20

            contentItem: ColumnLayout {
                id: studioLayout
                spacing: Theme.metrics.spacing

                Text {
                    Layout.fillWidth: true
                    text: "Theme Studio"
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: 34
                    font.weight: Theme.typography.weightBold
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 360
                    spacing: Theme.metrics.spacing

                    SectionCard { owner: page;
                        Layout.preferredWidth: Math.min(520, Math.max(420, (studioLayout.width - Theme.metrics.spacing) * 0.42))
                        Layout.fillHeight: true

                        Surface {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: Theme.metrics.cardRadius
                            color: Theme.colors.surface
                            neomorph: true

                            Item {
                                anchors.fill: parent
                                anchors.margins: 1
                                layer.enabled: true
                                

                                WeatherTexture {
                                    anchors.fill: parent
                                    mode: page.previewTextureMode()
                                    visible: page.controller.textureEnabled && page.controller.homeTexture !== "none"
                                }
                            }

                            Column {
                                anchors.left: parent.left
                                anchors.top: parent.top
                                anchors.margins: 22
                                spacing: 6
                                Text { text: "Home preview"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.subtitle; font.weight: Theme.typography.weightBold }
                                Text { text: page.controller.themePreset + " • " + (Theme.dark ? "Dark" : "Light"); color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                            }

                            Surface {
                                anchors.right: parent.right
                                anchors.bottom: parent.bottom
                                anchors.margins: 20
                                width: 176
                                height: 92
                                radius: 18
                                color: Theme.colors.tile
                                neomorph: true

                                Row {
                                    anchors.centerIn: parent
                                    spacing: 12
                                    AppIcon { anchors.verticalCenter: parent.verticalCenter; source: Icons.nav; size: 28; color: Theme.colors.accent }
                                    Column {
                                        anchors.verticalCenter: parent.verticalCenter
                                        spacing: 2
                                        Text { text: page.controller.time; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 28; font.weight: Theme.typography.weightBold }
                                        Text { text: page.controller.date; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                                    }
                                }
                            }
                        }
                    }

                    SectionCard { owner: page;
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: Theme.colors.surfaceVariant

                        Text { Layout.fillWidth: true; text: "System controls"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 24; font.weight: Theme.typography.weightBold }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 12
                            ModeButton {
                                owner: page
                                Layout.fillWidth: true
                                title: "Light"
                                icon: Icons.sun
                                selected: !Theme.dark
                                onPicked: {
                                    Theme.dark = false
                                    appBackend.darkTheme = false
                                }
                            }
                            ModeButton {
                                owner: page
                                Layout.fillWidth: true
                                title: "Dark"
                                icon: Icons.moon
                                selected: Theme.dark
                                onPicked: {
                                    Theme.dark = true
                                    appBackend.darkTheme = true
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Text { Layout.fillWidth: true; text: "Home texture overlay"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                            SwitchControl { checked: page.controller.textureEnabled; onToggled: function(c) { appBackend.textureEnabled = c } }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Text { Layout.fillWidth: true; text: "Weather-aware texture"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.caption }
                            SwitchControl { checked: page.controller.homeTexture === "weather"; onToggled: function(c) { appBackend.homeTexture = c ? "weather" : "clear" } }
                        }
                    }
                }

                SectionCard { owner: page;
                    Layout.fillWidth: true
                    Layout.preferredHeight: 260

                    Text {
                        Layout.fillWidth: true
                        text: "Accent presets"
                        color: Theme.colors.textPrimary
                        font.family: Theme.typography.family
                        font.pixelSize: 24
                        font.weight: Theme.typography.weightBold
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        columns: 2
                        rowSpacing: 12
                        columnSpacing: 12

                        AccentCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 72; title: "Ambient Indigo"; swatchColor: "#5B5CF0"; selected: page.controller.themePreset === "Ambient Indigo"; onPicked: appBackend.themePreset = "Ambient Indigo" }
                        AccentCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 72; title: "Eco Green"; swatchColor: "#06D982"; selected: page.controller.themePreset === "Eco Green"; onPicked: appBackend.themePreset = "Eco Green" }
                        AccentCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 72; title: "Alert Red"; swatchColor: "#FF4338"; selected: page.controller.themePreset === "Alert Red"; onPicked: appBackend.themePreset = "Alert Red" }
                        AccentCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 72; title: "Soft Surface"; swatchColor: Theme.colors.surface; selected: page.controller.themePreset === "Soft Surface"; onPicked: appBackend.themePreset = "Soft Surface" }
                    }
                }

                SectionCard { owner: page;
                    Layout.fillWidth: true
                    Layout.preferredHeight: 460

                    Text {
                        Layout.fillWidth: true
                        text: "Home screen textures"
                        color: Theme.colors.textPrimary
                        font.family: Theme.typography.family
                        font.pixelSize: 24
                        font.weight: Theme.typography.weightBold
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        columns: 3
                        rowSpacing: 14
                        columnSpacing: 14

                        TextureCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 130; title: "Weather"; textureMode: "weather"; selected: page.controller.homeTexture === "weather"; onPicked: appBackend.homeTexture = "weather" }
                        TextureCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 130; title: "Clear"; textureMode: "clear"; selected: page.controller.homeTexture === "clear"; onPicked: appBackend.homeTexture = "clear" }
                        TextureCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 130; title: "Cloud"; textureMode: "cloud"; selected: page.controller.homeTexture === "cloud"; onPicked: appBackend.homeTexture = "cloud" }
                        TextureCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 130; title: "Mist"; textureMode: "mist"; selected: page.controller.homeTexture === "mist"; onPicked: appBackend.homeTexture = "mist" }
                        TextureCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 130; title: "Rain"; textureMode: "rain"; selected: page.controller.homeTexture === "rain"; onPicked: appBackend.homeTexture = "rain" }
                        TextureCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 130; title: "Storm"; textureMode: "storm"; selected: page.controller.homeTexture === "storm"; onPicked: appBackend.homeTexture = "storm" }
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 6
                }
            }
        }
    }
}
