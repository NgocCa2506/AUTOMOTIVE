// NavigationPage.qml
// Full-screen Google Maps web application for Qt 5.12.2.
// The Google Maps search, directions, zoom and other controls are handled
// directly by Google Maps. No custom search panel is drawn by the Smart UI.

import QtQuick 2.12
import QtWebView 1.1

Item {
    id: page

    property var controller

    // Make absolutely sure this page consumes the complete StackLayout area.
    anchors.fill: parent
    clip: true

    WebView {
        id: mapView
        anchors.fill: parent
        width: parent.width
        height: parent.height

        // Google Maps itself provides:
        // - Search box
        // - Directions / route search
        // - Current location
        // - Zoom controls
        // - Layers / satellite / traffic, etc.
        url: "https://www.google.com/maps/@16.047079,108.206230,13z"
    }
}
