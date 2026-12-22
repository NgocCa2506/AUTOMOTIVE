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
    padding: 30
    topPadding: 20
    bottomPadding: 20



    contentItem: ColumnLayout {
        spacing: Theme.metrics.spacing

        RowLayout {
            Layout.fillWidth: true
            Text { Layout.fillWidth: true; text: "Parked mode"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 30; font.weight: Theme.typography.weightBold }
            Text { text: page.controller.parkedAllowed ? "Available while vehicle is parked" : "Driving safety lock active"; color: page.controller.parkedAllowed ? Theme.colors.textSecondary : Theme.colors.danger; font.family: Theme.typography.family; font.pixelSize: Theme.typography.subtitle }
            SwitchControl { checked: page.controller.vehicleMoving; onToggled: function(c) { vehicleControls.vehicleMoving = c } }
        }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            columns: 3
            rowSpacing: Theme.metrics.spacing
            columnSpacing: Theme.metrics.spacing

            AppTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.play; title: "Theater"; subtitle: "Video and entertainment"; accent: Theme.colors.danger }
            AppTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.search; title: "Browser"; subtitle: "Search, docs, and web apps"; accent: Theme.colors.accent }
            AppTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.music; title: "Studio"; subtitle: "Music, podcasts, radio"; accent: Theme.colors.success }
            AppTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.fan; title: "Camp comfort"; subtitle: "Climate and airflow presets"; accent: Theme.colors.accent }
            AppTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.battery; title: "Charging"; subtitle: "Schedule and charge limits"; accent: Theme.colors.success }
            AppTile { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.shield; title: "Sentry"; subtitle: "Security monitoring"; accent: Theme.colors.iconMuted }
        }
    }
}
