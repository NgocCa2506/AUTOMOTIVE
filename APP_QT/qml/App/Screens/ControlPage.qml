// Ramon-style Control screen for Professional Vehicle.
// IMPORTANT: only the Control tab visual was replaced. Energy and Setting tabs
// remain the original project components, and the persistent SideRail events
// remain in AppShell.qml.

import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Page {
    id: page
    property SystemController controller
    padding: 0
    background: Item {}

    header: Control {
        padding: 18
        leftPadding: 24
        rightPadding: 24
        bottomPadding: 0
        contentItem: RowLayout {
            NavTabBar {
                id: tabs
                Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                buttonWidth: 120
                currentIndex: page.controller.controlTab
                onCurrentIndexChanged: {
                    if (page.controller.controlTab !== currentIndex)
                        page.controller.controlTab = currentIndex
                }
                NavTabButton { text: "Control" }
                NavTabButton { text: "Energy" }
                NavTabButton { text: "Setting" }
            }
            Item { Layout.fillWidth: true }
        }
    }

    contentItem: StackLayout {
        id: pages
        currentIndex: tabs.currentIndex

        // ================================================================
        // RAMON CONTROL TAB — replaces the old Professional Vehicle view
        // ================================================================
        Item {
            id: ramonControl
            anchors.fill: parent

            // Responsive Ramon layout.  The dashboard is authored on a stable
            // 1100x620 design canvas and then uniformly scaled to the available
            // Control area.  This avoids the previous double-scaling problem
            // that made the cards tiny and caused text to overlap when resized.
            readonly property real designWidth: 1100
            readonly property real designHeight: 600
            readonly property real gap: 18
            readonly property real outerMargin: 16
            readonly property real contentWidth: designWidth - outerMargin * 2
            readonly property real contentHeight: designHeight - outerMargin * 2
            readonly property real colWidth: (contentWidth - gap * 2) / 3
            // Scale the complete dashboard from the ACTUAL available content area.
            // No hard upper limit means a large window uses its space instead of
            // leaving a large empty border; a small window scales everything down
            // uniformly so cards/text/icons keep their proportions.
            readonly property real responsiveScale: Math.max(0.25, Math.min(
                (width - outerMargin * 2) / designWidth,
                (height - outerMargin * 2) / designHeight))
            property int selectedPart: -1
            property bool mirrorWarningBlinking: false
            property bool mirrorBlinkOn: false

            readonly property color cardBg: Theme.dark ? "#151515" : "#FFFFFF"
            readonly property color cardDivider: Theme.dark ? "#252525" : "#E5E5EE"
            readonly property color cardInnerBg: Theme.dark ? "#1b1b1b" : "#F4F4F8"
            readonly property color cardInnerBorder: Theme.dark ? "#3a3a3a" : "#D0D0DC"

            readonly property bool dataVisible: page.controller.centralLock

            function selectPart(part) {
                selectedPart = part
                if (part >= 0 && part <= 3)
                    page.controller.tirePressureWarning = part
            }

            function sourceForPart(part) {
                switch (part) {
                case 0: return "qrc:/assets/ramon/carIcons/leftTopTire.png"
                case 1: return "qrc:/assets/ramon/carIcons/righttopTire.png"
                case 2: return "qrc:/assets/ramon/carIcons/lowerLeftire.png"
                case 3: return "qrc:/assets/ramon/carIcons/lowerRightTire.png"
                case 4: return "qrc:/assets/ramon/carIcons/DriverSeat.png"
                case 5: return "qrc:/assets/ramon/carIcons/DriverSideSeat.png"
                case 6: return "qrc:/assets/ramon/carIcons/BackSeat.png"
                case 7: return "qrc:/assets/ramon/carIcons/LeftSideMirror.png"
                case 8: return "qrc:/assets/ramon/carIcons/RightSideMirror.png"
                case 9: return "qrc:/assets/ramon/carIcons/frontEngine.png"
                case 10: return "qrc:/assets/ramon/carIcons/BackStorage.png"
                default: return "qrc:/assets/ramon/carIcons/vehical.png"
                }
            }

            // Lock/unlock always flashes BOTH mirrors.  The ! warning button
            // remains a separate action with its own warning animation.
            function startUnlockMirrorBlink() {
                mirrorWarningBlinking = false
                warningMirrorAnimation.stop()
                unlockMirrorAnimation.stop()
                mirrorBlinkOn = false
                unlockMirrorAnimation.start()
            }

            function startMirrorWarningBlink() {
                unlockMirrorAnimation.stop()
                // A warning must never keep the previously selected wheel/seat
                // highlighted. Only the two mirror overlays are animated.
                selectedPart = -1
                mirrorWarningBlinking = true
                mirrorBlinkOn = false
                warningMirrorAnimation.start()
                esp32.sendCommand("setWarning", true)
            }

            function stopMirrorWarningBlink() {
                mirrorWarningBlinking = false
                warningMirrorAnimation.stop()
                mirrorBlinkOn = false
                esp32.sendCommand("setWarning", false)
            }

            LockMenu {
                id: lockMenu
                parent: Overlay.overlay
                lockedNow: page.controller.centralLock
                onToggleLock: ramonControl.toggleCentralLockWithBlink()
            }

            function toggleCentralLockWithBlink() {
                var wasLocked = page.controller.centralLock
                vehicleControls.toggleCentralLock()
                selectedPart = -1
                notifPanel.closeAll()
                // Both locking and unlocking flash BOTH mirrors exactly two times.
                // The animation is independent of the selected wheel/seat.
                stopMirrorWarningBlink()
                mirrorBlinkOn = false
                startUnlockMirrorBlink()
            }

            // The mirror artwork is a transparent full-car PNG with only the
            // selected mirror highlighted. PropertyAction/PauseAnimation is
            // used instead of a Timer so the warning blink is deterministic
            // on Qt 5.12. Both mirror overlays use the same blink state.
            SequentialAnimation {
                id: unlockMirrorAnimation
                loops: 2
                PropertyAction { target: ramonControl; property: "mirrorBlinkOn"; value: true }
                PauseAnimation { duration: 260 }
                PropertyAction { target: ramonControl; property: "mirrorBlinkOn"; value: false }
                PauseAnimation { duration: 260 }
                onStopped: ramonControl.mirrorBlinkOn = false
            }

            SequentialAnimation {
                id: warningMirrorAnimation
                loops: Animation.Infinite
                PropertyAction { target: ramonControl; property: "mirrorBlinkOn"; value: true }
                PauseAnimation { duration: 300 }
                PropertyAction { target: ramonControl; property: "mirrorBlinkOn"; value: false }
                PauseAnimation { duration: 300 }
            }

            // Warning (!) state is stored in the ESP32 NVS: follow it on connect / change.
            // Phase 7 fix: warningMirrorAnimation is an id (not a property of ramonControl),
            // and the state comes from the parsed JSON (esp32.warnState), not from indexOf().
            Connections {
                target: esp32
                onWarnStateChanged: {
                    if (esp32.warnState && !ramonControl.mirrorWarningBlinking) {
                        unlockMirrorAnimation.stop()
                        ramonControl.selectedPart = -1
                        ramonControl.mirrorWarningBlinking = true
                        ramonControl.mirrorBlinkOn = false
                        warningMirrorAnimation.start()
                    } else if (!esp32.warnState && ramonControl.mirrorWarningBlinking) {
                        ramonControl.mirrorWarningBlinking = false
                        warningMirrorAnimation.stop()
                        ramonControl.mirrorBlinkOn = false
                    }
                }
            }

            // Phase 7: tire with a sensor DTC blinks (all faulty tires blink together).
            property bool tireBlinkOn: true
            Timer {
                interval: 400
                repeat: true
                running: vehicleData.anyTireFault
                onTriggered: ramonControl.tireBlinkOn = !ramonControl.tireBlinkOn
                onRunningChanged: if (!running) ramonControl.tireBlinkOn = true
            }

            function tireDotColor(level) {
                switch (level) {
                case "red": return "#CB2020"
                case "yellow": return "#FFB800"
                case "good": return "#75682E"          // default look of the design
                default: return Theme.dark ? "#3A3A3A" : "#C8C8D2"   // no data
                }
            }

            Row {
                id: dashboard
                anchors.centerIn: parent
                width: ramonControl.designWidth
                height: ramonControl.designHeight
                spacing: ramonControl.gap
                transform: Scale {
                    origin.x: dashboard.width / 2
                    origin.y: dashboard.height / 2
                    xScale: ramonControl.responsiveScale
                    yScale: ramonControl.responsiveScale
                }

                // ========================================================
                // LEFT COLUMN — vehicle + lock/warning actions
                // ========================================================
                Column {
                    id: leftColumn
                    width: ramonControl.colWidth
                    height: parent.height
                    spacing: ramonControl.gap

                    Rectangle {
                        id: vehicleCard
                        width: parent.width
                        height: Math.max(1, parent.height * 0.78)
                        radius: 15
                        color: ramonControl.cardBg

                        Text {
                            anchors.top: parent.top
                            anchors.topMargin: Math.max(14, parent.height * 0.055)
                            anchors.left: parent.left
                            anchors.leftMargin: parent.width * 0.09
                            text: "Your Vehicle"
                            color: Theme.colors.textSecondary
                            font.family: Theme.typography.family
                            font.pixelSize: Math.max(16, Math.min(24, parent.width * 0.075))
                            font.bold: true
                        }

                        // Keep the car image at its native 205:415 aspect ratio.
                        // The wheel indicators are children of this exact visual
                        // area, so they stay centered inside the four wheel graphics
                        // at every window size.
                        Item {
                            id: vehicleVisual
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.top: parent.top
                            anchors.topMargin: parent.height * 0.15
                            height: Math.min(parent.height * 0.80, parent.width * 0.76 * 415 / 205)
                            width: height * 205 / 415

                            Image {
                                id: vehicleImage
                                anchors.fill: parent
                                source: ramonControl.sourceForPart(ramonControl.selectedPart)
                                fillMode: Image.Stretch
                                smooth: true
                                mipmap: true
                            }

                            // Mirrors (phase 7): the transparent asset contains BOTH mirror
                            // highlights; each half is clipped so left / right can light alone.
                            // Priority: warning blink > lock/unlock blink > IR obstacle (steady).
                            Repeater {
                                model: [ { side: 0 }, { side: 1 } ]
                                delegate: Item {
                                    x: modelData.side === 0 ? 0 : vehicleVisual.width / 2
                                    width: vehicleVisual.width / 2
                                    height: vehicleVisual.height
                                    clip: true
                                    z: 30
                                    opacity: vehicleData.mirrorLit(modelData.side === 0 ? vehicleData.mirrorLeft : vehicleData.mirrorRight,
                                                                   unlockMirrorAnimation.running,
                                                                   ramonControl.mirrorWarningBlinking,
                                                                   ramonControl.mirrorBlinkOn) ? 1.0 : 0.0
                                    Image {
                                        x: modelData.side === 0 ? 0 : -vehicleVisual.width / 2
                                        width: vehicleVisual.width
                                        height: vehicleVisual.height
                                        source: "qrc:/assets/ramon/carIcons/BothSideMirrors.png"
                                        fillMode: Image.Stretch
                                        smooth: true
                                        mipmap: true
                                    }
                                }
                            }

                            // Every important vehicle part is clickable, just like Ramon.
                            Repeater {
                                model: [
                                    { part: 0, px: 0.1585, py: 0.1980, w: 0.20, h: 0.16 },
                                    { part: 1, px: 0.8365, py: 0.1980, w: 0.20, h: 0.16 },
                                    { part: 2, px: 0.1585, py: 0.7420, w: 0.20, h: 0.16 },
                                    { part: 3, px: 0.8365, py: 0.7420, w: 0.20, h: 0.16 },
                                    { part: 4, px: 0.33,   py: 0.4230, w: 0.23, h: 0.12 },
                                    { part: 5, px: 0.67,   py: 0.4230, w: 0.23, h: 0.12 },
                                    { part: 6, px: 0.50,   py: 0.5960, w: 0.30, h: 0.12 },
                                    { part: 7, px: 0.055,  py: 0.3430, w: 0.22, h: 0.14 },
                                    { part: 8, px: 0.945,  py: 0.3430, w: 0.22, h: 0.14 },
                                    { part: 9, px: 0.50,   py: 0.1050, w: 0.34, h: 0.18 },
                                    { part: 10,px: 0.50,   py: 0.91,   w: 0.34, h: 0.18 }
                                ]
                                delegate: Rectangle {
                                    x: vehicleVisual.width * modelData.px - width / 2
                                    y: vehicleVisual.height * modelData.py - height / 2
                                    width: vehicleVisual.width * modelData.w
                                    height: vehicleVisual.height * modelData.h
                                    color: "transparent"
                                    // Invisible hit area only; no selection rectangle is drawn.
                                    border.width: 0
                                    radius: 0
                                    z: 40

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: ramonControl.selectPart(modelData.part)
                                    }
                                }
                            }

                            // Tire status dots (phase 7): colour from the BMP280 pressure and the
                            // thresholds in Settings, blinking when the tire has a DTC (sensor fault or low pressure, phase 8).
                            Repeater {
                                model: [
                                    { tire: 0, px: 0.1585, py: 0.1980 },
                                    { tire: 1, px: 0.8365, py: 0.1980 },
                                    { tire: 2, px: 0.1585, py: 0.7420 },
                                    { tire: 3, px: 0.8365, py: 0.7420 }
                                ]
                                delegate: Rectangle {
                                    readonly property var t: vehicleData.tires[modelData.tire]
                                    x: vehicleVisual.width * modelData.px - width / 2
                                    y: vehicleVisual.height * modelData.py - height / 2
                                    width: Math.max(12, Math.min(22, vehicleVisual.width * 0.085))
                                    height: width
                                    radius: width / 2
                                    color: ramonControl.tireDotColor(t ? t.level : "unknown")
                                    border.width: 1
                                    border.color: Qt.lighter(color, 1.2)
                                    opacity: (t && t.blink && !ramonControl.tireBlinkOn) ? 0.15 : 1.0
                                    z: 45
                                }
                            }
                        }

                        // Phase 7: shown while no valid JSON came from the ESP32 for 3 s.
                        Rectangle {
                            visible: !esp32.connected
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: Math.max(8, parent.height * 0.03)
                            width: parent.width * 0.86
                            height: Math.max(26, parent.height * 0.07)
                            radius: height / 2
                            color: "#33CB2020"
                            border.color: "#CB2020"
                            border.width: 1
                            z: 60
                            Text {
                                anchors.centerIn: parent
                                text: "Không kết nối với xe"
                                color: "#FF5A5A"
                                font.family: Theme.typography.family
                                font.pixelSize: Math.max(11, Math.min(16, parent.width * 0.06))
                                font.bold: true
                            }
                        }
                    }

                    Rectangle {
                        id: leftActions
                        width: parent.width
                        height: Math.max(1, parent.height - vehicleCard.height - leftColumn.spacing)
                        radius: 15
                        color: ramonControl.cardBg

                        Row {
                            anchors.fill: parent
                            anchors.margins: Math.max(10, parent.width * 0.08)
                            spacing: 0

                            Item {
                                width: (parent.width - 2) / 2
                                height: parent.height
                                AppIcon {
                                    anchors.centerIn: parent
                                    source: page.controller.centralLock ? Icons.lock : Icons.unlock
                                    size: Math.min(parent.width, parent.height) * 0.58
                                    color: page.controller.centralLock ? (Theme.dark ? "#FFFFFF" : "#1B1B24") : (Theme.dark ? "#777777" : "#A0A0B0")
                                }
                                // Phase 9: the lock icon opens the vehicle menu (door lock, power, updates)
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: lockMenu.open()
                                }
                            }

                            Rectangle {
                                width: 2
                                height: parent.height
                                color: ramonControl.cardDivider
                            }

                            Item {
                                width: (parent.width - 2) / 2
                                height: parent.height
                                AppIcon {
                                    anchors.centerIn: parent
                                    source: Icons.warning
                                    size: Math.min(parent.width, parent.height) * 0.62
                                    color: ramonControl.mirrorWarningBlinking ? "#FFB800" : (Theme.dark ? "#777777" : "#A0A0B0")
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        if (ramonControl.mirrorWarningBlinking) {
                                            ramonControl.stopMirrorWarningBlink()
                                        } else {
                                            // ! always flashes BOTH mirrors, never the
                                            // wheel/seat that was selected previously.
                                            ramonControl.selectedPart = -1
                                            page.controller.tirePressureWarning = -1
                                            // The ! button is an independent warning action:
                                            // it flashes BOTH mirrors and does not open the
                                            // sensor-detail panel.
                                            ramonControl.startMirrorWarningBlink()
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // ========================================================
                // MIDDLE COLUMN — settings + power controls
                // ========================================================
                Column {
                    id: middleColumn
                    visible: ramonControl.dataVisible
                    width: ramonControl.colWidth
                    height: parent.height
                    spacing: ramonControl.gap

                    Rectangle {
                        id: settingsCard
                        width: parent.width
                        height: Math.max(1, parent.height * 0.58)
                        radius: 15
                        color: ramonControl.cardBg

                        Text {
                            id: settingsTitle
                            visible: ramonControl.selectedPart < 0
                            anchors.left: parent.left
                            anchors.leftMargin: parent.width * 0.08
                            anchors.top: parent.top
                            anchors.topMargin: parent.height * 0.14
                            text: "Settings"
                            color: Theme.colors.textSecondary
                            font.family: Theme.typography.family
                            font.pixelSize: Math.max(16, Math.min(24, parent.width * 0.075))
                            font.bold: true
                        }

                        Row {
                            id: settingsPrompt
                            visible: ramonControl.selectedPart < 0
                            anchors.centerIn: parent
                            width: parent.width * 0.86
                            spacing: parent.width * 0.06

                            Text {
                                text: "←"
                                color: Theme.colors.textPrimary
                                font.pixelSize: Math.max(28, Math.min(42, parent.width * 0.12))
                                anchors.verticalCenter: parent.verticalCenter
                            }

                            Text {
                                width: parent.width - parent.children[0].width - parent.spacing
                                text: "Select a part to view or\nchange settings"
                                color: Theme.colors.textSecondary
                                font.family: Theme.typography.family
                                font.pixelSize: Math.max(11, Math.min(16, settingsCard.width * 0.045))
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.WordWrap
                                anchors.verticalCenter: parent.verticalCenter
                            }
                        }

                        Rectangle {
                            id: settingsDivider
                            visible: ramonControl.selectedPart < 0
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: parent.width * 0.08
                            anchors.rightMargin: parent.width * 0.08
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: parent.height * 0.20
                            height: 2
                            color: ramonControl.cardDivider
                        }

                        MouseArea {
                            id: settingsCardMouse
                            visible: ramonControl.selectedPart < 0
                            anchors.fill: parent
                            onClicked: page.controller.controlTab = 2
                        }

                        RamonVehiclePartPanel {
                            id: vehiclePartPanel
                            visible: ramonControl.selectedPart >= 0
                            anchors.fill: parent
                            part: ramonControl.selectedPart
                            onBackPressed: ramonControl.selectedPart = -1
                        }
                    }

                    Rectangle {
                        id: powerCard
                        width: parent.width
                        height: Math.max(1, parent.height - settingsCard.height - middleColumn.spacing)
                        radius: 15
                        color: ramonControl.cardBg
                        property int mode: page.controller.hybridMode ? 0 : 2

                        // Use anchors instead of a Column so the footer never
                        // escapes the card when the Control area is short.
                        Text {
                            id: powerTitle
                            anchors.left: parent.left
                            anchors.leftMargin: parent.width * 0.07
                            anchors.top: parent.top
                            anchors.topMargin: parent.height * 0.10
                            anchors.right: parent.right
                            anchors.rightMargin: parent.width * 0.07
                            text: "Power Controls"
                            color: Theme.colors.textSecondary
                            font.family: Theme.typography.family
                            font.pixelSize: Math.max(15, Math.min(24, parent.width * 0.075))
                            font.bold: true
                            elide: Text.ElideRight
                        }

                        Row {
                            id: modeRow
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: parent.width * 0.06
                            anchors.rightMargin: parent.width * 0.06
                            anchors.top: powerTitle.bottom
                            anchors.topMargin: parent.height * 0.04
                            height: Math.min(parent.height * 0.18, 46)
                            spacing: 2

                            Text {
                                width: modeRow.height * 0.8
                                height: modeRow.height
                                text: "‹"
                                color: Theme.colors.textPrimary
                                font.pixelSize: Math.max(24, Math.min(40, modeRow.height))
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: powerCard.mode = Math.max(0, powerCard.mode - 1)
                                }
                            }

                            Text {
                                width: modeRow.width - modeRow.height * 1.6 - 4
                                height: modeRow.height
                                text: powerCard.mode === 0 ? "ECO Mode" :
                                      powerCard.mode === 1 ? "Sport Mode" : "Normal"
                                color: powerCard.mode === 0 ? "#4EB93D" :
                                       powerCard.mode === 1 ? "#00A3FF" : Theme.colors.textPrimary
                                font.family: Theme.typography.family
                                font.pixelSize: Math.max(14, Math.min(23, powerCard.width * 0.065))
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: powerCard.mode = (powerCard.mode + 1) % 3
                                }
                            }

                            Text {
                                width: modeRow.height * 0.8
                                height: modeRow.height
                                text: "›"
                                color: Theme.colors.textPrimary
                                font.pixelSize: Math.max(24, Math.min(40, modeRow.height))
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: powerCard.mode = Math.min(2, powerCard.mode + 1)
                                }
                            }
                        }

                        Text {
                            id: modeDescription
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: parent.width * 0.07
                            anchors.rightMargin: parent.width * 0.07
                            anchors.top: modeRow.bottom
                            anchors.topMargin: parent.height * 0.025
                            height: Math.max(28, parent.height * 0.23)
                            text: powerCard.mode === 0 ?
                                "ECO Mode saves on battery consumption as you drive." :
                                powerCard.mode === 1 ?
                                "Sport Mode gives you a more engaging drive, but uses up more battery." :
                                "Normal Mode gives you a balance between performance & battery life."
                            color: Theme.colors.textSecondary
                            font.family: Theme.typography.family
                            font.pixelSize: Math.max(9, Math.min(15, powerCard.width * 0.043))
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            wrapMode: Text.WordWrap
                            maximumLineCount: 3
                            clip: true
                        }

                        Rectangle {
                            id: powerDivider
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: parent.width * 0.07
                            anchors.rightMargin: parent.width * 0.07
                            anchors.bottom: powerOffRow.top
                            anchors.bottomMargin: parent.height * 0.045
                            height: 4
                            radius: 4
                            color: ramonControl.cardDivider
                        }

                        Row {
                            id: powerOffRow
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: parent.height * 0.08
                            height: Math.max(24, Math.min(36, parent.height * 0.16))
                            spacing: Math.max(4, parent.width * 0.018)

                            Text {
                                width: parent.width - boltIcon.width - parent.spacing
                                height: parent.height
                                text: "Vehicle Power Off"
                                color: "#CB2020"
                                font.family: Theme.typography.family
                                font.pixelSize: Math.max(11, Math.min(20, powerCard.width * 0.055))
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                elide: Text.ElideRight
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: vehicleControls.setVehicleMoving(false)
                                }
                            }

                            AppIcon {
                                id: boltIcon
                                width: height
                                height: parent.height
                                source: Icons.bolt
                                size: Math.max(16, Math.min(28, parent.height * 0.8))
                                color: "#CB2020"
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: vehicleControls.setVehicleMoving(false)
                                }
                            }
                        }
                    }
                }

                // ========================================================
                // RIGHT COLUMN — clock + battery + notifications
                // ========================================================
                Column {
                    id: rightColumn
                    visible: ramonControl.dataVisible
                    width: ramonControl.colWidth
                    height: parent.height
                    spacing: ramonControl.gap

                    Rectangle {
                        id: clockCard
                        width: parent.width
                        height: Math.max(1, parent.height * 0.22)
                        radius: 15
                        color: ramonControl.cardBg

                        Column {
                            anchors.centerIn: parent
                            spacing: Math.max(3, parent.height * 0.035)
                            Text {
                                id: clockText
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: Qt.formatTime(new Date(), "h:mm AP")
                                color: Theme.colors.textPrimary
                                font.family: Theme.typography.family
                                font.pixelSize: Math.max(22, Math.min(36, clockCard.width * 0.11))
                                font.bold: true
                            }
                            Text {
                                id: dateText
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: Qt.formatDate(new Date(), "dddd, MMMM d yyyy")
                                color: Theme.colors.textSecondary
                                font.family: Theme.typography.family
                                font.pixelSize: Math.max(9, Math.min(14, clockCard.width * 0.04))
                            }
                            Timer {
                                interval: 1000
                                running: true
                                repeat: true
                                onTriggered: {
                                    clockText.text = Qt.formatTime(new Date(), "h:mm AP")
                                    dateText.text = Qt.formatDate(new Date(), "dddd, MMMM d yyyy")
                                }
                            }
                        }
                    }

                    Rectangle {
                        id: batteryCard
                        width: parent.width
                        height: Math.max(1, parent.height * 0.38)
                        radius: 15
                        color: ramonControl.cardBg

                        Row {
                            anchors.fill: parent
                            anchors.margins: Math.max(12, parent.width * 0.07)
                            spacing: parent.width * 0.07

                            Column {
                                width: parent.width * 0.28
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: Math.max(7, batteryCard.height * 0.04)

                                Text {
                                    text: "Battery"
                                    color: Theme.colors.textSecondary
                                    font.family: Theme.typography.family
                                    font.pixelSize: Math.max(15, Math.min(22, batteryCard.width * 0.065))
                                    font.bold: true
                                }
                                Item {
                                    id: batteryVisual
                                    width: parent.width * 0.70
                                    height: batteryCard.height * 0.43

                                    Image {
                                        anchors.fill: parent
                                        source: powerCard.mode === 0 ?
                                            "qrc:/assets/ramon/icons/BatteryIcon.svg" :
                                            powerCard.mode === 1 ?
                                            "qrc:/assets/ramon/icons/BatteryIcon_sports.svg" :
                                            (Theme.dark ?
                                                "qrc:/assets/ramon/icons/BatteryIcon_normal.svg" :
                                                "qrc:/assets/ramon/icons/BatteryIcon_normal_light.svg")
                                        fillMode: Image.PreserveAspectFit
                                        smooth: true
                                        mipmap: true
                                    }

                                    // Match the Ramon battery card: Eco shows a
                                    // white leaf inside the battery; Sport shows
                                    // a white performance/bolt icon. Normal stays clean.
                                    AppIcon {
                                        anchors.centerIn: parent
                                        visible: powerCard.mode !== 2
                                        source: powerCard.mode === 0 ? Icons.leaf : Icons.bolt
                                        size: Math.min(parent.width, parent.height) * 0.28
                                        color: "#FFFFFF"
                                    }
                                }
                                // Phase 7: real 3S battery from the INA219 when connected:
                                // < 20 % red, > 90 % green, charging green, otherwise white.
                                Text {
                                    text: vehicleData.batteryValid ? vehicleData.batteryPercent + "%"
                                                                   : Math.round(page.controller.batteryLevel * 100) + "%"
                                    color: {
                                        if (vehicleData.batteryValid) {
                                            if (vehicleData.batteryColor === "red") return "#CB2020"
                                            if (vehicleData.batteryColor === "green") return "#4EB93D"
                                            return Theme.dark ? "#FFFFFF" : Theme.colors.textPrimary
                                        }
                                        return powerCard.mode === 0 ? "#4EB93D" :
                                               powerCard.mode === 1 ? "#00A3FF" : Theme.colors.textPrimary
                                    }
                                    font.family: Theme.typography.family
                                    font.pixelSize: Math.max(16, Math.min(24, batteryCard.width * 0.07))
                                    font.bold: true
                                    anchors.horizontalCenter: parent.horizontalCenter
                                }
                                Text {
                                    visible: vehicleData.charging || vehicleData.batteryLow
                                    text: vehicleData.charging ? "Đang sạc" : "Pin yếu"
                                    color: vehicleData.charging ? "#4EB93D" : "#CB2020"
                                    font.family: Theme.typography.family
                                    font.pixelSize: Math.max(10, Math.min(14, batteryCard.width * 0.042))
                                    font.bold: true
                                    anchors.horizontalCenter: parent.horizontalCenter
                                }
                            }

                            Column {
                                width: parent.width * 0.58
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: Math.max(4, batteryCard.height * 0.025)

                                Text {
                                    text: "Est. Distance"
                                    color: Theme.colors.textPrimary
                                    font.family: Theme.typography.family
                                    font.pixelSize: Math.max(15, Math.min(22, batteryCard.width * 0.065))
                                    font.bold: true
                                }
                                Text {
                                    text: Math.round(page.controller.rangeKm * 0.58) + " miles left"
                                    color: powerCard.mode === 0 ? "#4EB93D" :
                                           powerCard.mode === 1 ? "#00A3FF" : Theme.colors.textPrimary
                                    font.family: Theme.typography.family
                                    font.pixelSize: Math.max(11, Math.min(16, batteryCard.width * 0.045))
                                    font.bold: true
                                }
                                Text { text: "with Normal Mode:"; color: Theme.colors.textSecondary; font.pixelSize: Math.max(8, Math.min(11, batteryCard.width * 0.032)) }
                                Text { text: Math.round(page.controller.rangeKm * 0.50) + " miles left"; color: Theme.colors.textPrimary; font.pixelSize: Math.max(10, Math.min(15, batteryCard.width * 0.043)); font.bold: true }
                                Text { text: "with Sport Mode:"; color: Theme.colors.textSecondary; font.pixelSize: Math.max(8, Math.min(11, batteryCard.width * 0.032)) }
                                Text { text: Math.round(page.controller.rangeKm * 0.41) + " miles left"; color: Theme.colors.textPrimary; font.pixelSize: Math.max(10, Math.min(15, batteryCard.width * 0.043)); font.bold: true }
                            }
                        }
                    }

                    Rectangle {
                        id: notificationCard
                        width: parent.width
                        height: Math.max(1, parent.height - clockCard.height - batteryCard.height - rightColumn.spacing * 2)
                        radius: 15
                        color: ramonControl.cardBg
                        clip: true

                        // Phase 8: real notifications from the ESP32 (summary -> list -> detail).
                        VehicleNotifications {
                            id: notifPanel
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.bottom: expanded ? parent.bottom : notificationDivider.top
                            anchors.leftMargin: expanded ? Math.max(10, parent.width * 0.05) : parent.width * 0.07
                            anchors.rightMargin: expanded ? Math.max(10, parent.width * 0.05) : parent.width * 0.07
                            anchors.topMargin: Math.max(10, Math.min(18, parent.height * 0.07))
                            anchors.bottomMargin: expanded ? Math.max(10, parent.width * 0.05) : 4
                            innerBg: ramonControl.cardInnerBg
                            innerBorder: ramonControl.cardInnerBorder
                            dividerColor: ramonControl.cardDivider
                        }

                        Rectangle {
                            id: notificationDivider
                            visible: !notifPanel.expanded
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: parent.width * 0.07
                            anchors.rightMargin: parent.width * 0.07
                            anchors.bottom: esp32StatusRow.top
                            anchors.bottomMargin: Math.max(5, parent.height * 0.035)
                            height: Math.max(2, Math.min(4, parent.height * 0.025))
                            radius: 4
                            color: ramonControl.cardDivider
                        }

                        Row {
                            id: esp32StatusRow
                            visible: !notifPanel.expanded
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: parent.width * 0.07
                            anchors.rightMargin: parent.width * 0.07
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: parent.height * 0.08
                            height: Math.max(20, Math.min(28, parent.height * 0.18))
                            spacing: 8

                            Rectangle {
                                width: 8
                                height: 8
                                radius: 4
                                anchors.verticalCenter: parent.verticalCenter
                                color: esp32.connected ? "#4EB93D" : "#CB2020"
                            }

                            Text {
                                anchors.verticalCenter: parent.verticalCenter
                                width: parent.width - 16
                                text: {
                                    if (!esp32.connected)
                                        return esp32.portOpen ? "ESP32: " + esp32.portName + " - đang chờ dữ liệu..."
                                                              : "Không kết nối với xe"
                                    if (esp32.ipAddress && esp32.ipAddress.length > 0 && esp32.ipAddress !== "0.0.0.0")
                                        return "ESP32 IP: " + esp32.ipAddress
                                    return "ESP32: " + esp32.portName + " (Connected)"
                                }
                                color: esp32.connected ? Theme.colors.textPrimary : Theme.colors.textSecondary
                                font.family: Theme.typography.family
                                font.pixelSize: Math.max(10, Math.min(16, notificationCard.width * 0.048))
                                font.bold: true
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }
        }

        // ORIGINAL PROJECT — deliberately preserved
        EnergyView { controller: page.controller }
        SettingsView { controller: page.controller }
    }
}
