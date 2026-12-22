// AppLauncherPage.qml
// Full feature launcher opened by the sidebar menu.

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
    topPadding: 20
    padding: 30



    contentItem: ColumnLayout {
        spacing: Theme.metrics.spacing

        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: "Apps & vehicle controls"
                color: Theme.colors.textPrimary
                font.family: Theme.typography.family
                font.pixelSize: 30
                font.weight: Theme.typography.weightBold
            }
            Text {
                text: page.controller.date
                color: Theme.colors.textSecondary
                font.family: Theme.typography.family
                font.pixelSize: Theme.typography.subtitle
            }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 3
            rowSpacing: Theme.metrics.spacing
            columnSpacing: Theme.metrics.spacing

            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.hotspot; title: "Quick Settings"; subtitle: "Connectivity, brightness, volume"; targetIndex: 4; accent: Theme.colors.accent }
            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.nav; title: "Navigation"; subtitle: "Routes, ETA, chargers, parking"; targetIndex: 5; accent: Theme.colors.accent }
            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.car; title: "Vehicle Status"; subtitle: "Doors, windows, tires, service"; targetIndex: 6; accent: Theme.colors.success }
            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.music; title: "YouTube"; subtitle: "Watch videos & entertainment"; targetIndex: 7; accent: Theme.colors.danger }
            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.person; title: "Profiles"; subtitle: "Driver presets and preferences"; targetIndex: 8; accent: Theme.colors.success }
            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.notification; title: "Notifications"; subtitle: "Vehicle, calls, weather, service"; targetIndex: 9; accent: Theme.colors.danger }
            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.volume; title: "Voice Assistant"; subtitle: "Hands-free commands"; targetIndex: 10; accent: Theme.colors.accent }
            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.play; title: "Parked Mode"; subtitle: "Media and apps while parked"; targetIndex: 11; accent: Theme.colors.success }
            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.shield; title: "Safety"; subtitle: "Driving lockouts and assist states"; targetIndex: 12; accent: Theme.colors.danger }
            LaunchCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.brightness; title: "Theme Studio"; subtitle: "Day/night, accents, textures"; targetIndex: 13; accent: Theme.colors.accent }
        }
    }
}
