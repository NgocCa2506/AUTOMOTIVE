// ClimateBar.qml
// The bottom climate strip: a rounded soft-UI bar with icon segments and two
// temperature steppers, separated by thin dividers.
//
//     ClimateBar {
//         leftTemp: controller.driverTemp
//         rightTemp: controller.passengerTemp
//         onLeftTempStep: controller.driverTemp += delta
//         onRightTempStep: controller.passengerTemp += delta
//     }

import QtQuick 2.12
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import App.Theme 1.0
import App.Icons 1.0

TabBar {
    id: control

    property real leftTemp: 18.0
    property real rightTemp: 18.0

    // delta is +0.5 / -0.5
    signal leftTempStep(real delta)
    signal rightTempStep(real delta)

    leftPadding: 10
    rightPadding: 10
    padding: 20
    bottomPadding: 0

    background: Item {
        implicitHeight: 84
    }

    // ---- Inline parts -----------------------------------------------------






    // ---- Layout -----------------------------------------------------------
    contentItem: RowLayout {
        spacing: 0

        Seg { owner: control;
            iconsource: Icons.steering
            topleftradius: height / 2
            bottomleftradius: height / 2
        }
        Sep { owner: control;}
        Seg { owner: control; iconsource: Icons.seat }
        Sep { owner: control;}
        Temp { owner: control; value: control.leftTemp; onStep: function(d) { control.leftTempStep(d) } }
        Sep { owner: control;}
        Seg { owner: control; iconsource: Icons.fan }
        Sep { owner: control;}
        Temp { owner: control; value: control.rightTemp; onStep: function(d) { control.rightTempStep(d) } }
        Sep { owner: control;}
        Seg { owner: control; iconsource: Icons.seat }
        Sep { owner: control;}
        Seg { owner: control;
            iconsource: Icons.defrost
            toprightradius: height / 2
            bottomrightradius: height / 2
        }
    }
}
