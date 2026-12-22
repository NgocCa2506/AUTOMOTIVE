// HomePage.qml
// Home dashboard (clock, shortcuts, weather card) with an in-page 5-day weather
// detail view. Tapping the weather card opens the detail; back returns.

import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Item {
    id: page
    property SystemController controller
    readonly property int homeWidgetMaxWidth: 460
    readonly property int homeWidgetMinWidth: 320
    readonly property int homeWidgetWidth: Math.max(homeWidgetMinWidth,
                                                    Math.min(homeWidgetMaxWidth, width - 604))
    readonly property int homeWidgetHeight: 280

    function wIcon(name) {
        switch (name) {
        case "wSun":    return Icons.wSun
        case "wCloud":  return Icons.wCloud
        case "wPartly": return Icons.wPartly
        case "wRain":   return Icons.wRain
        case "wStorm":  return Icons.wStorm
        }
        return Icons.wCloud
    }

    function widgetComponent(name) {
        switch (name) {
        case "music": return musicWidgetComponent
        case "energy": return energyWidgetComponent
        case "quick": return quickWidgetComponent
        case "navigation": return navigationWidgetComponent
        case "climate": return climateWidgetComponent
        case "tires": return tiresWidgetComponent
        case "trip": return tripWidgetComponent
        case "calendar": return calendarWidgetComponent
        case "calls": return callsWidgetComponent
        default: return weatherWidgetComponent
        }
    }

    function widgetLabel(name) {
        switch (name) {
        case "music": return "Music"
        case "energy": return "Energy"
        case "quick": return "Quick"
        case "navigation": return "Navigation"
        case "climate": return "Climate"
        case "tires": return "Vehicle"
        case "trip": return "Trip"
        case "calendar": return "Calendar"
        case "calls": return "Calls"
        default: return "Weather"
        }
    }

    function homeTextureMode() {
        return page.controller.homeTexture === "weather"
               ? page.controller.weatherTexture
               : page.controller.homeTexture
    }

    readonly property var availableWidgets: [
        "weather", "music", "navigation", "energy", "quick",
        "climate", "tires", "trip", "calendar", "calls"
    ]

    // ---- Shortcut pill ----------------------------------------------------


























    StackLayout {
        anchors.fill: parent
        currentIndex: page.controller.weatherDetailOpen ? 1 : 0

        // ================= Dashboard =================
        Item {
            id: dashboard

            WeatherTexture {
                anchors.fill: parent
                mode: page.homeTextureMode()
                visible: page.controller.textureEnabled && page.controller.homeTexture !== "none"
            }

            StatusBar {
                id: homeStatus
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 30
                anchors.rightMargin: 30
                anchors.topMargin: 18
                network: page.controller.network
                time: page.controller.time
                date: page.controller.date
            }

            Surface {
                anchors.right: parent.right
                anchors.top: homeStatus.bottom
                anchors.topMargin: 14
                anchors.rightMargin: 30

                width: 132
                height: 38

                radius: height / 2
                color: Theme.colors.tile
                neomorph: true
                pressed: editMouse.pressed

                contentItem: Text {
                    text: page.controller.homeWidgetEditorOpen ? "Done" : "Edit widgets"
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: 14
                    font.weight: Theme.typography.weightMedium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                MouseArea {
                    id: editMouse
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: page.controller.homeWidgetEditorOpen = !page.controller.homeWidgetEditorOpen
                }
            }

            // left: clock + date + shortcuts
            Column {
                id: primaryDashboard
                anchors.left: parent.left
                anchors.leftMargin: Theme.metrics.paddingLg + 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 10

                Text {
                    text: page.controller.time
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: 88
                    font.weight: Theme.typography.weightBold
                }
                Text {
                    text: page.controller.date
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: 24
                    font.weight: Theme.typography.weightMedium
                }
                Row {
                    spacing: 16
                    topPadding: 12
                    ShortcutPill { owner: page;
                        icon: Icons.home
                        label: "Home"
                        onClicked: page.controller.weatherDetailOpen = false
                    }
                    ShortcutPill { owner: page; icon: Icons.briefcase; label: "Company" }
                }
            }

            // right: customizable swipeable widget panel
            SwipeView {
                id: homeWidgetSwipe
                readonly property int shadowPadding: 24
                readonly property int cardWidth: Math.max(page.homeWidgetMinWidth,
                                                          Math.min(page.homeWidgetMaxWidth,
                                                                   parent.width - primaryDashboard.x
                                                                   - primaryDashboard.implicitWidth
                                                                   - Theme.metrics.paddingLg * 3))

                anchors.right: parent.right
                anchors.rightMargin: Math.max(0, Theme.metrics.paddingLg - shadowPadding)
                anchors.verticalCenter: parent.verticalCenter

                width: cardWidth + shadowPadding * 2
                height: page.homeWidgetHeight + shadowPadding * 2
                clip: true
                interactive: !page.controller.homeWidgetEditorOpen

                onCountChanged: {
                    if (currentIndex >= count)
                        currentIndex = Math.max(0, count - 1)
                }

                Repeater {
                    model: page.controller.homeWidgets.length

                    delegate: Item {
                        width: homeWidgetSwipe.width
                        height: homeWidgetSwipe.height

                        WidgetSlot { owner: page;
                            anchors.fill: parent
                            anchors.margins: homeWidgetSwipe.shadowPadding
                            slotIndex: index
                            widgetKey: page.controller.homeWidgets[index]
                            widgetSize: "large"
                            editorOpen: page.controller.homeWidgetEditorOpen
                        }
                    }
                }
            }

            PageIndicator {
                id: homeWidgetIndicator
                anchors.horizontalCenter: homeWidgetSwipe.horizontalCenter
                anchors.top: homeWidgetSwipe.bottom
                anchors.topMargin: 20
                count: homeWidgetSwipe.count
                currentIndex: homeWidgetSwipe.currentIndex
                spacing: 8

                delegate: Rectangle {
                    width: index === homeWidgetIndicator.currentIndex ? 22 : 8
                    height: 8
                    radius: 4
                    color: index === homeWidgetIndicator.currentIndex ? Theme.colors.accent : Theme.colors.iconMuted
                    opacity: index === homeWidgetIndicator.currentIndex ? 0.85 : 0.35

                    Behavior on width {
                        NumberAnimation { duration: Theme.motion.fast; easing.type: Easing.OutCubic }
                    }
                    Behavior on opacity {
                        NumberAnimation { duration: Theme.motion.fast }
                    }
                }
            }


            Component {
                id: weatherWidgetComponent
                WeatherHomeWidget { owner: page;
                    controller: page.controller
                    iconSource: page.wIcon(page.controller.weatherIcon)
                    onOpened: page.controller.weatherDetailOpen = true
                }
            }
            Component {
                id: musicWidgetComponent
                MusicHomeWidget { owner: page; controller: page.controller }
            }
            Component {
                id: energyWidgetComponent
                EnergyHomeWidget { owner: page; controller: page.controller }
            }
            Component {
                id: quickWidgetComponent
                QuickHomeWidget { owner: page; controller: page.controller }
            }
            Component {
                id: navigationWidgetComponent
                NavigationHomeWidget { owner: page; controller: page.controller }
            }
            Component {
                id: climateWidgetComponent
                ClimateHomeWidget { owner: page; controller: page.controller }
            }
            Component {
                id: tiresWidgetComponent
                TiresHomeWidget { owner: page; controller: page.controller }
            }
            Component {
                id: tripWidgetComponent
                TripHomeWidget { owner: page; controller: page.controller }
            }
            Component {
                id: calendarWidgetComponent
                CalendarHomeWidget { owner: page; controller: page.controller }
            }
            Component {
                id: callsWidgetComponent
                CallsHomeWidget { owner: page; controller: page.controller }
            }
        }

        // ================= 5-day detail =================
        Item {
            id: detail

            WeatherTexture {
                anchors.fill: parent
                mode: page.homeTextureMode()
                visible: page.controller.textureEnabled && page.controller.homeTexture !== "none"
                opacity: Theme.dark ? 0.32 : 0.12
            }

            // top bar
            RowLayout {
                id: detailTop
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: 34
                anchors.rightMargin: 32
                anchors.topMargin: 24
                height: 42
                spacing: 30

                AppIcon {
                    source: Icons.back; size: 24; color: Theme.colors.icon
                    MouseArea {
                        anchors.fill: parent; anchors.margins: -10
                        cursorShape: Qt.PointingHandCursor
                        onClicked: page.controller.weatherDetailOpen = false
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: page.controller.city
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: 29
                    font.weight: Theme.typography.weightMedium
                    verticalAlignment: Text.AlignVCenter
                }
                AppIcon { source: Icons.more; size: 22; color: Theme.colors.icon }
            }

            Item {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: detailTop.bottom
                anchors.bottom: parent.bottom
                anchors.topMargin: 42

                // current conditions
                Column {
                    id: currentWeather
                    anchors.left: parent.left
                    anchors.leftMargin: 34
                    anchors.top: parent.top
                    spacing: 6
                    Text {
                        text: page.controller.weatherTemp + "°"
                        color: Theme.colors.textPrimary
                        font.family: Theme.typography.family
                        font.pixelSize: 42
                        font.weight: Theme.typography.weightMedium
                    }
                    Text {
                        text: page.controller.weatherCondition
                        color: Theme.colors.textSecondary
                        font.family: Theme.typography.family
                        font.pixelSize: 16
                    }
                    Text {
                        text: "Chance of Rain: " + page.controller.rainChance + "%"
                        color: Theme.colors.textSecondary
                        font.family: Theme.typography.family
                        font.pixelSize: 16
                    }
                }

                Image {
                    anchors.left: currentWeather.left
                    anchors.top: currentWeather.bottom
                    anchors.topMargin: 30
                    width: 118; height: 118
                    source: page.wIcon(page.controller.weatherIcon)
                    fillMode: Image.PreserveAspectFit
                    smooth: true; mipmap: true
                }

                // 5-day forecast — fixed-width, top-aligned columns
                Row {
                    anchors.left: parent.left
                    anchors.leftMargin: 265
                    anchors.right: parent.right
                    anchors.rightMargin: 42
                    anchors.top: parent.top
                    spacing: 38
                    Repeater {
                        model: page.controller.forecast
                        delegate: Column {
                            width: 104
                            spacing: 9

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.day
                                color: Theme.colors.textPrimary
                                font.family: Theme.typography.family
                                font.pixelSize: 17
                                font.weight: Theme.typography.weightMedium
                            }
                            Item {
                                width: parent.width
                                height: 86
                                Image {
                                    anchors.centerIn: parent
                                    width: 64; height: 64
                                    source: page.wIcon(modelData.icon)
                                    fillMode: Image.PreserveAspectFit
                                    smooth: true; mipmap: true
                                }
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.lo + "°/" + modelData.hi + "°"
                                color: Theme.colors.textPrimary
                                font.family: Theme.typography.family
                                font.pixelSize: 22
                                font.weight: Theme.typography.weightMedium
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.cond
                                color: Theme.colors.textSecondary
                                font.family: Theme.typography.family
                                font.pixelSize: 15
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "Rain " + modelData.rain + "%"
                                color: Theme.colors.textSecondary
                                font.family: Theme.typography.family
                                font.pixelSize: 15
                            }
                        }
                    }
                }
            }
        }
    }
}
