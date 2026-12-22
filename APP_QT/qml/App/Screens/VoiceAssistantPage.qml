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



    contentItem: RowLayout {
        spacing: Theme.metrics.spacing

        Control {
            Layout.leftMargin: 20
            Layout.topMargin: 20
            Layout.bottomMargin: 20
            Layout.preferredWidth: 390
            Layout.fillHeight: true

            background: Surface {
                radius: Theme.metrics.cardRadius
                color: Theme.colors.tile
                neomorph: true
            }

            ColumnLayout {
                anchors.centerIn: parent
                spacing: 22

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    width: 160; height: 160; radius: 80
                    color: Theme.colors.accent
                    opacity: 0.22
                    AppIcon { anchors.centerIn: parent; source: Icons.volume; size: 64; color: Theme.colors.accent }
                }

                Text { Layout.alignment: Qt.AlignHCenter; text: "Listening"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 34; font.weight: Theme.typography.weightBold }
                Text { Layout.alignment: Qt.AlignHCenter; text: "\"Where would you like to go?\""; color: Theme.colors.textSecondary; font.family: Theme.typography.family; font.pixelSize: Theme.typography.subtitle }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.metrics.spacing

            Flickable {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                contentWidth: width
                contentHeight: commandColumn.height

                Control {
                    width: parent.width
                    padding: 20

                    contentItem: ColumnLayout {
                        id: commandColumn
                        spacing: Theme.metrics.spacing

                        Text { text: "Suggested commands"; color: Theme.colors.textPrimary; font.family: Theme.typography.family; font.pixelSize: 30; font.weight: Theme.typography.weightBold }

                        CommandCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 76; icon: Icons.nav; text: "Navigate home avoiding tolls" }
                        CommandCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 76; icon: Icons.fan; text: "Set driver temperature to 22 degrees" }
                        CommandCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 76; icon: Icons.music; text: "Play my daily recommended playlist" }
                        CommandCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 76; icon: Icons.bolt; text: "Find a fast charger on my route" }
                        CommandCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 76; icon: Icons.lock; text: "Lock doors and close windows" }
                        CommandCard { owner: page; Layout.fillWidth: true; Layout.preferredHeight: 76; icon: Icons.warning; text: "Show weather along my route" }

                        Item {
                            Layout.preferredHeight: 20
                        }
                    }
                }
            }
        }
    }
}
