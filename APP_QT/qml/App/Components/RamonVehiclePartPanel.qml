import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import QtGraphicalEffects 1.0
import App.Theme 1.0
import App.Icons 1.0

Rectangle {
    id: root
    color: Theme.dark ? "#151515" : "#FFFFFF"
    radius: 15
    clip: true

    property int part: -1
    signal backPressed()

    function titleForPart() {
        switch (root.part) {
        case 0: return "Tire Pressure"
        case 1: return "Tire Pressure"
        case 2: return "Tire Pressure"
        case 3: return "Tire Pressure"
        case 4: return "Seat Adjustment"
        case 5: return "Seat Adjustment"
        case 6: return "Seat Adjustment"
        case 7: return "Mirror Adjustment"
        case 8: return "Mirror Adjustment"
        case 9: return "Engine Settings"
        case 10: return "Back Storage"
        default: return "Settings"
        }
    }

    Text {
        id: pageTitle
        anchors.left: parent.left
        anchors.leftMargin: parent.width * 0.08
        anchors.top: parent.top
        anchors.topMargin: Math.max(12, parent.height * 0.07)
        text: root.titleForPart()
        color: Theme.colors.textSecondary
        font.family: Theme.typography.family
        font.pixelSize: Math.max(16, Math.min(24, parent.width * 0.075))
        font.bold: true
    }

    Text {
        id: backButton
        anchors.right: parent.right
        anchors.rightMargin: parent.width * 0.07
        anchors.top: parent.top
        anchors.topMargin: Math.max(10, parent.height * 0.055)
        text: "‹"
        color: Theme.colors.textPrimary
        font.pixelSize: Math.max(30, Math.min(42, parent.width * 0.13))
        width: 30
        height: 42
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        MouseArea { anchors.fill: parent; onClicked: root.backPressed() }
    }

    // Tire pressure — same 2x2 presentation as Ramon.
    GridLayout {
        visible: root.part >= 0 && root.part <= 3
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: pageTitle.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: parent.width * 0.10
        anchors.rightMargin: parent.width * 0.08
        anchors.topMargin: Math.max(12, parent.height * 0.07)
        anchors.bottomMargin: Math.max(10, parent.height * 0.07)
        columns: 2
        rows: 2
        rowSpacing: Math.max(8, parent.height * 0.045)
        columnSpacing: Math.max(10, parent.width * 0.06)

        // Phase 7: real BMP280 data (MCU1 #1/#2 = front L/R, MCU3 #1/#2 = back L/R),
        // kPa, colour from the thresholds in Settings, sensor fault = red + warning icon.
        Repeater {
            model: 4
            delegate: RamonTirePressureInfo {
                readonly property var t: vehicleData.tires[index]
                Layout.fillWidth: true
                Layout.fillHeight: true
                title: t ? t.label : ""
                selected: root.part === index
                valueText: (t && t.valid) ? t.kPa.toFixed(1) : "--"
                unit: "kPa"
                detail: !t || !t.online ? "Không có dữ liệu"
                      : (t.fault ? "Lỗi cảm biến" : (t.lowDtc ? "Áp suất thấp (DTC)"
                      : (t.valid ? t.tempC.toFixed(1) + " °C · MCU" + t.ecu + " #" + (t.idx + 1) : "--")))
                stateColor: {
                    if (!t || !t.online) return Theme.colors.textSecondary
                    if (t.fault || t.lowDtc || t.level === "red") return "#FF0000"
                    if (t.level === "yellow") return "#FFB800"
                    if (t.level === "good") return Theme.colors.textPrimary
                    return Theme.colors.textSecondary
                }
                warning: !!t && t.level === "yellow"
                error: !!t && (t.fault || t.lowDtc || t.level === "red")
            }
        }
    }

    // Seat Adjustment — compact Ramon-style layout.
    // The icons are deliberately smaller and the three rows share the available
    // height so they never overlap when the dashboard is scaled down.
    Item {
        id: seatSettings
        visible: root.part >= 4 && root.part <= 6
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: pageTitle.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: parent.width * 0.06
        anchors.rightMargin: parent.width * 0.06
        anchors.topMargin: Math.max(8, parent.height * 0.025)
        anchors.bottomMargin: Math.max(8, parent.height * 0.025)

        property var driverIcons: [
            "mdi--car-seat.svg", "mdi--car-seat-heater.svg",
            "mdi--car-seat-cooler.svg", "mdi--seat-recline-extra.svg",
            "mdi--seat-passenger.svg", "mdi--seat-legroom-normal.svg",
            "mdi--seat-legroom-extra.svg", "mdi--seat-individual-suite.svg",
            "mdi--seat-flat-angled.svg"
        ]
        property var rearIcons: [
            "mdi--car-seat.svg", "mdi--car-seat-heater.svg",
            "mdi--car-seat-cooler.svg", "mdi--seat-recline-extra.svg",
            "mdi--seat-passenger.svg"
        ]

        Column {
            anchors.fill: parent
            spacing: Math.max(2, height * 0.012)

            Item {
                width: parent.width
                height: (parent.height - parent.spacing * 2) / 3

                Text {
                    anchors.top: parent.top
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width
                    height: Math.max(16, parent.height * 0.22)
                    text: qsTr("Driver’s Seat")
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Math.max(9, Math.min(14, parent.height * 0.13))
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                Row {
                    anchors.top: parent.top
                    anchors.topMargin: parent.height * 0.23
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Math.min(parent.width * 0.76, 240)
                    spacing: 4

                    Item {
                        width: Math.max(22, parent.height * 0.28)
                        height: parent.height
                        Text { anchors.centerIn: parent; text: "‹"; color: Theme.colors.textPrimary; font.pixelSize: Math.max(22, Math.min(34, parent.height * 0.55)) }
                        MouseArea { anchors.fill: parent; onClicked: driverSwipe.currentIndex = Math.max(0, driverSwipe.currentIndex - 1) }
                    }

                    SwipeView {
                        id: driverSwipe
                        width: parent.width - parent.children[0].width - parent.children[2].width - parent.spacing * 2
                        height: parent.height
                        clip: true
                        currentIndex: 0
                        Repeater {
                            model: seatSettings.driverIcons
                            delegate: Item {
                                Image {
                                    anchors.centerIn: parent
                                    width: Math.min(38, parent.width * 0.48)
                                    height: Math.min(38, parent.height * 0.66)
                                    source: "qrc:/assets/ramon/seatIcons/" + modelData
                                    fillMode: Image.PreserveAspectFit
                                    smooth: true
                                    mipmap: true
                                }
                            }
                        }
                    }

                    Item {
                        width: Math.max(22, parent.height * 0.28)
                        height: parent.height
                        Text { anchors.centerIn: parent; text: "›"; color: Theme.colors.textPrimary; font.pixelSize: Math.max(22, Math.min(34, parent.height * 0.55)) }
                        MouseArea { anchors.fill: parent; onClicked: driverSwipe.currentIndex = Math.min(driverSwipe.count - 1, driverSwipe.currentIndex + 1) }
                    }
                }
            }

            Item {
                width: parent.width
                height: (parent.height - parent.spacing * 2) / 3

                Text {
                    anchors.top: parent.top
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width
                    height: Math.max(16, parent.height * 0.22)
                    text: qsTr("Driver’s Side Seat")
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Math.max(9, Math.min(14, parent.height * 0.13))
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                Row {
                    anchors.top: parent.top
                    anchors.topMargin: parent.height * 0.23
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Math.min(parent.width * 0.76, 240)
                    spacing: 4

                    Item {
                        width: Math.max(22, parent.height * 0.28); height: parent.height
                        Text { anchors.centerIn: parent; text: "‹"; color: Theme.colors.textPrimary; font.pixelSize: Math.max(22, Math.min(34, parent.height * 0.55)) }
                        MouseArea { anchors.fill: parent; onClicked: sideSwipe.currentIndex = Math.max(0, sideSwipe.currentIndex - 1) }
                    }
                    SwipeView {
                        id: sideSwipe
                        width: parent.width - parent.children[0].width - parent.children[2].width - parent.spacing * 2
                        height: parent.height
                        clip: true
                        currentIndex: 0
                        Repeater {
                            model: seatSettings.driverIcons
                            delegate: Item {
                                Image {
                                    anchors.centerIn: parent
                                    width: Math.min(38, parent.width * 0.48)
                                    height: Math.min(38, parent.height * 0.66)
                                    source: "qrc:/assets/ramon/seatIcons/" + modelData
                                    fillMode: Image.PreserveAspectFit
                                    smooth: true
                                    mipmap: true
                                }
                            }
                        }
                    }
                    Item {
                        width: Math.max(22, parent.height * 0.28); height: parent.height
                        Text { anchors.centerIn: parent; text: "›"; color: Theme.colors.textPrimary; font.pixelSize: Math.max(22, Math.min(34, parent.height * 0.55)) }
                        MouseArea { anchors.fill: parent; onClicked: sideSwipe.currentIndex = Math.min(sideSwipe.count - 1, sideSwipe.currentIndex + 1) }
                    }
                }
            }

            Item {
                width: parent.width
                height: (parent.height - parent.spacing * 2) / 3

                Text {
                    anchors.top: parent.top
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width
                    height: Math.max(16, parent.height * 0.22)
                    text: qsTr("Driver’s Back Seat")
                    color: Theme.colors.textSecondary
                    font.family: Theme.typography.family
                    font.pixelSize: Math.max(9, Math.min(14, parent.height * 0.13))
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                Row {
                    anchors.top: parent.top
                    anchors.topMargin: parent.height * 0.23
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Math.min(parent.width * 0.76, 240)
                    spacing: 4

                    Item {
                        width: Math.max(22, parent.height * 0.28); height: parent.height
                        Text { anchors.centerIn: parent; text: "‹"; color: Theme.colors.textPrimary; font.pixelSize: Math.max(22, Math.min(34, parent.height * 0.55)) }
                        MouseArea { anchors.fill: parent; onClicked: rearSwipe.currentIndex = Math.max(0, rearSwipe.currentIndex - 1) }
                    }
                    SwipeView {
                        id: rearSwipe
                        width: parent.width - parent.children[0].width - parent.children[2].width - parent.spacing * 2
                        height: parent.height
                        clip: true
                        currentIndex: 0
                        Repeater {
                            model: seatSettings.rearIcons
                            delegate: Item {
                                Image {
                                    anchors.centerIn: parent
                                    width: Math.min(38, parent.width * 0.48)
                                    height: Math.min(38, parent.height * 0.66)
                                    source: "qrc:/assets/ramon/seatIcons/" + modelData
                                    fillMode: Image.PreserveAspectFit
                                    smooth: true
                                    mipmap: true
                                }
                            }
                        }
                    }
                    Item {
                        width: Math.max(22, parent.height * 0.28); height: parent.height
                        Text { anchors.centerIn: parent; text: "›"; color: Theme.colors.textPrimary; font.pixelSize: Math.max(22, Math.min(34, parent.height * 0.55)) }
                        MouseArea { anchors.fill: parent; onClicked: rearSwipe.currentIndex = Math.min(rearSwipe.count - 1, rearSwipe.currentIndex + 1) }
                    }
                }
            }
        }
    }

    // Mirror Adjustment — intentionally empty. Only the title and back arrow
    // remain, exactly as requested; there is no prompt/content in this panel.

    ColumnLayout {
        visible: root.part === 9
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: pageTitle.bottom
        anchors.margins: parent.width * 0.08
        anchors.topMargin: Math.max(24, parent.height * 0.13)
        spacing: 12
        Text { text: "Engine status"; color: Theme.colors.textPrimary; font.pixelSize: 15; font.bold: true }
        Text { text: "READY"; color: "#4EB93D"; font.pixelSize: 22; font.bold: true }
        Text { text: "Oil temperature      92 °C"; color: Theme.colors.textPrimary; font.pixelSize: 13 }
        Text { text: "Coolant              87 °C"; color: Theme.colors.textPrimary; font.pixelSize: 13 }
        Text { text: "Next service         2,400 km"; color: Theme.colors.textSecondary; font.pixelSize: 13 }
    }

    ColumnLayout {
        visible: root.part === 10
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: pageTitle.bottom
        anchors.margins: parent.width * 0.08
        anchors.topMargin: Math.max(24, parent.height * 0.13)
        spacing: 14
        Text { text: "Rear storage"; color: Theme.colors.textPrimary; font.pixelSize: 16; font.bold: true }
        Text { text: "Closed"; color: "#4EB93D"; font.pixelSize: 22; font.bold: true }
        Button { text: "Open / Close"; Layout.alignment: Qt.AlignLeft; onClicked: {} }
    }
}
