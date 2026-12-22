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
    property int selectedProfile: controller.driverProfile === "Guest" ? 1
                                  : controller.driverProfile === "Family" ? 2 : 0





    contentItem: ColumnLayout {
        spacing: Theme.metrics.spacing

        Text { text: "Driver profiles"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 30; font.weight: Theme.typography.weightBold }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.metrics.spacing

            ColumnLayout {
                Layout.preferredWidth: 430
                Layout.fillHeight: true
                spacing: Theme.metrics.spacing

                ProfileCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; name: "Adesh"; detail: "Sport seat • Dark theme • Weather widget"; selected: page.selectedProfile === 0; onPicked: { page.selectedProfile = 0; appBackend.driverProfile = "Adesh" } }
                ProfileCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; name: "Guest"; detail: "Comfort seat • Light theme • Music widget"; selected: page.selectedProfile === 1; onPicked: { page.selectedProfile = 1; appBackend.driverProfile = "Guest" } }
                ProfileCard { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; name: "Family"; detail: "Eco climate • Safety prompts • Nav widget"; selected: page.selectedProfile === 2; onPicked: { page.selectedProfile = 2; appBackend.driverProfile = "Family" } }
            }

            GridLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                columns: 2
                rowSpacing: Theme.metrics.spacing
                columnSpacing: Theme.metrics.spacing

                StatCard { Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.seat; value: "Seat"; label: "Saved position 2"; accent: Theme.colors.accent }
                StatCard { Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.fan; value: "22°"; label: "Preferred cabin"; accent: Theme.colors.success }
                StatCard { Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.brightness; value: page.controller.themePreset; label: "Theme preset"; accent: Theme.colors.accent }
                StatCard { Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.home; value: page.controller.homeWidgets[0]; label: "Primary widget"; accent: Theme.colors.success }
            }
        }
    }
}
