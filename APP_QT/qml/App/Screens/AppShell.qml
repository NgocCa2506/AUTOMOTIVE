// AppShell.qml
// Application frame: paints the canvas + floating panel, hosts the persistent
// SideRail, and swaps pages based on the rail selection.
//
// Rail mapping: nav -> Home, music -> Music, car -> Control, menu -> App Launcher.

import QtQuick 2.12
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Components 1.0
import App.Controllers 1.0

Item {
    id: shell

    implicitWidth: 1180
    implicitHeight: 520

    // Shared application state
    SystemController { id: system }

    Component.onCompleted: Theme.dark = appBackend.darkTheme

    Connections {
        target: appBackend
        onSettingsChanged: {
            Theme.dark = appBackend.darkTheme
        }
    }

    // Canvas
    Rectangle {
        anchors.fill: parent
        color: Theme.colors.background
        Behavior on color { ColorAnimation { duration: Theme.motion.normal } }
    }

    // Floating panel. Keep margins proportional so the 15.6-inch layout
    // remains balanced at 1366x768 and when the window is resized.
    readonly property real panelMargin: Math.max(12, Math.min(22, Math.min(width, height) * 0.025))
    readonly property real contentDesignWidth: 1288
    readonly property real contentDesignHeight: 740
    // WebViews (Music, Navigation, YouTube) use the real viewport size so QtWebView is not rendered
    // as a scaled-down surface with unused space around it.
    readonly property real pageScale: (system.navIndex === 1 || system.navIndex === 5 || system.navIndex === 7) ? 1.0 : Math.max(0.72, Math.min(1.0,
        Math.min((panel.width - rail.width) / contentDesignWidth,
                 panel.height / contentDesignHeight)))

    Surface {
        id: panel
        anchors.fill: parent
        anchors.margins: shell.panelMargin
        radius: Theme.metrics.panelRadius
        color: Theme.colors.surface
        elevated: true

        SideRail {
            id: rail
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            hours: "09"
            minutes: "35"
            currentIndex: system.navIndex
            onActivated: function(index) { system.navIndex = index }
        }

        Item {
            id: pageViewport
            anchors.left: rail.right
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            clip: true

            StackLayout {
                id: pages
                width: pageViewport.width / shell.pageScale
                height: pageViewport.height / shell.pageScale
                anchors.centerIn: pageViewport
                transform: Scale {
                    origin.x: pages.width / 2
                    origin.y: pages.height / 2
                    xScale: shell.pageScale
                    yScale: shell.pageScale
                }
            // rail: nav (0) -> Home, music (1) -> Music, car (2) -> Control,
            // menu (3) -> App Launcher, 4+ -> feature screens
            currentIndex: system.navIndex

            HomePage { controller: system }
            MusicPage { controller: system }
            ControlPage { controller: system }
            AppLauncherPage { controller: system }
            InfotainmentPage { controller: system }
            NavigationPage { controller: system }
            VehicleStatusPage { controller: system }
            ClimatePage { controller: system }
            DriverProfilesPage { controller: system }
            NotificationsPage { controller: system }
            VoiceAssistantPage { controller: system }
            ParkedModePage { controller: system }
            SafetyPage { controller: system }
                ThemeStudioPage { controller: system }
            }
        }
    }

    // Phase 9: blocks the whole app while an update sequence runs, then shows the result
    UpdateProgressOverlay { anchors.fill: parent }
}
