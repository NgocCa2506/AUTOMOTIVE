import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0
import App.Components 1.0
import App.Controllers 1.0

Surface {

        property var owner
        id: card
        default property alias content: body.data

        radius: Theme.metrics.cardRadius
        color: Theme.colors.tile
        neomorph: true

        ColumnLayout {
            id: body
            anchors.fill: parent
            anchors.margins: 20
            spacing: 14
        }
    
}
