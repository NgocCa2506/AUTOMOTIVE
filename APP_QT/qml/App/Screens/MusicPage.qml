// MusicPage.qml
// Full-screen Google Search web browser with navigation toolbar for Qt 5.12.2.

import QtQuick 2.12
import QtQuick.Controls 2.5
import QtWebView 1.1
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0

Item {
    id: page

    property var controller

    anchors.fill: parent
    clip: true

    Column {
        anchors.fill: parent

        // ========================================================
        // TOP BROWSER TOOLBAR
        // ========================================================
        Rectangle {
            id: navBar
            width: parent.width
            height: 48
            color: Theme.dark ? "#151515" : "#F5F5FA"
            border.color: Theme.dark ? "#252525" : "#E0E0EB"
            border.width: 1
            z: 10

            Row {
                id: navControls
                anchors.left: parent.left
                anchors.leftMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8

                // NÚT QUAY LẠI (BACK)
                Rectangle {
                    width: 34
                    height: 34
                    radius: 8
                    color: backMouse.pressed ? (Theme.dark ? "#333333" : "#E2E2EA") :
                           backMouse.containsMouse ? (Theme.dark ? "#242424" : "#ECECF2") : "transparent"
                    opacity: googleView.canGoBack ? 1.0 : 0.35

                    AppIcon {
                        anchors.centerIn: parent
                        source: Icons.back
                        size: 18
                        color: Theme.colors.textPrimary
                    }

                    MouseArea {
                        id: backMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: googleView.canGoBack ? Qt.PointingHandCursor : Qt.ArrowCursor
                        enabled: googleView.canGoBack
                        onClicked: googleView.goBack()
                    }
                }

                // NÚT TIẾN TỚI (FORWARD)
                Rectangle {
                    width: 34
                    height: 34
                    radius: 8
                    color: forwardMouse.pressed ? (Theme.dark ? "#333333" : "#E2E2EA") :
                           forwardMouse.containsMouse ? (Theme.dark ? "#242424" : "#ECECF2") : "transparent"
                    opacity: googleView.canGoForward ? 1.0 : 0.35

                    AppIcon {
                        anchors.centerIn: parent
                        source: Icons.back
                        rotation: 180
                        size: 18
                        color: Theme.colors.textPrimary
                    }

                    MouseArea {
                        id: forwardMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: googleView.canGoForward ? Qt.PointingHandCursor : Qt.ArrowCursor
                        enabled: googleView.canGoForward
                        onClicked: googleView.goForward()
                    }
                }

                // NÚT TẢI LẠI (RELOAD)
                Rectangle {
                    width: 34
                    height: 34
                    radius: 8
                    color: reloadMouse.pressed ? (Theme.dark ? "#333333" : "#E2E2EA") :
                           reloadMouse.containsMouse ? (Theme.dark ? "#242424" : "#ECECF2") : "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: "↻"
                        font.pixelSize: 20
                        font.bold: true
                        color: Theme.colors.textPrimary
                    }

                    MouseArea {
                        id: reloadMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: googleView.reload()
                    }
                }

                // NÚT TRANG CHỦ (HOME)
                Rectangle {
                    width: 34
                    height: 34
                    radius: 8
                    color: homeMouse.pressed ? (Theme.dark ? "#333333" : "#E2E2EA") :
                           homeMouse.containsMouse ? (Theme.dark ? "#242424" : "#ECECF2") : "transparent"

                    AppIcon {
                        anchors.centerIn: parent
                        source: Icons.home
                        size: 18
                        color: Theme.colors.textPrimary
                    }

                    MouseArea {
                        id: homeMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            urlInput.text = "https://www.google.com"
                            googleView.url = "https://www.google.com"
                        }
                    }
                }
            }

            // THANH ĐỊA CHỈ / TÌM KIẾM
            Rectangle {
                anchors.left: navControls.right
                anchors.leftMargin: 12
                anchors.right: parent.right
                anchors.rightMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                height: 34
                radius: 17
                color: Theme.dark ? "#202020" : "#FFFFFF"
                border.color: urlInput.activeFocus ? "#00A3FF" : (Theme.dark ? "#333333" : "#D0D0DC")
                border.width: 1

                AppIcon {
                    id: searchIcon
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    source: Icons.search
                    size: 16
                    color: Theme.colors.textSecondary
                }

                TextInput {
                    id: urlInput
                    anchors.left: searchIcon.right
                    anchors.leftMargin: 8
                    anchors.right: parent.right
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    text: "https://www.google.com"
                    color: Theme.colors.textPrimary
                    font.family: Theme.typography.family
                    font.pixelSize: 13
                    selectByMouse: true
                    clip: true

                    onAccepted: {
                        var target = text.trim()
                        if (target.length === 0)
                            return
                        if (target.indexOf("http://") === 0 || target.indexOf("https://") === 0) {
                            googleView.url = target
                        } else if (target.indexOf(".") !== -1 && target.indexOf(" ") === -1) {
                            googleView.url = "https://" + target
                        } else {
                            googleView.url = "https://www.google.com/search?q=" + encodeURIComponent(target)
                        }
                        urlInput.focus = false
                    }
                }
            }

            // THANH TIẾN ĐỘ TẢI TRANG (PROGRESS BAR)
            Rectangle {
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                height: 2
                width: parent.width * (googleView.loadProgress / 100.0)
                color: "#00A3FF"
                visible: googleView.loading && googleView.loadProgress < 100
            }
        }

        // ========================================================
        // WEB VIEW
        // ========================================================
        WebView {
            id: googleView
            width: parent.width
            height: parent.height - navBar.height
            url: "https://www.google.com"

            onUrlChanged: {
                var u = url.toString()
                if (u.length > 0 && !urlInput.activeFocus) {
                    urlInput.text = u
                }
            }

            // Tự động chuyển mọi liên kết mở tab mới (target="_blank" hoặc window.open)
            // thành mở ngay trong trang hiện tại để có thể load và nhấn Quay lại được
            onLoadingChanged: {
                var injectScript =
                    "(function() {" +
                    "  try {" +
                    "    window.open = function(u) { if (u) window.location.href = u; return window; };" +
                    "    document.addEventListener('click', function(e) {" +
                    "      var a = e.target && e.target.closest ? e.target.closest('a') : null;" +
                    "      if (a && a.href) {" +
                    "        a.target = '_self';" +
                    "      }" +
                    "    }, true);" +
                    "  } catch(err) {}" +
                    "})();"
                googleView.runJavaScript(injectScript)
            }
        }
    }
}
