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
        Text { text: "Safety states"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 30; font.weight: Theme.typography.weightBold }

        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 2
            rowSpacing: Theme.metrics.spacing
            columnSpacing: Theme.metrics.spacing

            SafetyRow { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.shield; title: "Driving lockouts"; state: "Enabled"; active: true }
            SafetyRow { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.warning; title: "Large touch mode"; state: "Auto"; active: true }
            SafetyRow { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.road; title: "Lane assist"; state: "Ready"; active: true }
            SafetyRow { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.volume; title: "Voice first prompts"; state: "On"; active: true }
            SafetyRow { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.notification; title: "Reduce notifications"; state: "Driving"; active: false }
            SafetyRow { owner: page; Layout.fillWidth: true; Layout.fillHeight: true; icon: Icons.info; title: "Emergency info"; state: "Configured"; active: true }
        }
    }
}
