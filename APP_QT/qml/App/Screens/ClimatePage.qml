// ClimatePage.qml
// Full-screen YouTube web application for Qt 5.12.2.
// Replaced Climate Control with embedded YouTube.

import QtQuick 2.12
import QtWebView 1.1

Item {
    id: page

    property var controller

    // Make absolutely sure this page consumes the complete StackLayout area.
    anchors.fill: parent
    clip: true

    WebView {
        id: youtubeView
        anchors.fill: parent
        width: parent.width
        height: parent.height

        url: "https://www.youtube.com"
    }
}
