import QtQuick 2.15
import QtQuick.Controls 2.15

// Slider with a purple capsule handle and two-tone groove.
Slider {
    id: root

    implicitWidth:  200
    implicitHeight: 32
    from:   0.0
    to:     1.0
    stepSize: 0.01

    background: Rectangle {
        x:      root.leftPadding
        y:      root.topPadding + root.availableHeight / 2 - height / 2
        width:  root.availableWidth
        height: 4
        radius: 2
        color:  "#3A3A3C"

        // Active (left) portion
        Rectangle {
            width:  root.visualPosition * parent.width
            height: parent.height
            radius: parent.radius
            color:  "#7B1FA2"
        }
    }

    handle: Rectangle {
        x:      root.leftPadding + root.visualPosition * (root.availableWidth - width)
        y:      root.topPadding  + root.availableHeight / 2 - height / 2
        width:  20
        height: 20
        radius: height / 2
        color:  "#7B1FA2"

        Behavior on x {
            enabled: !root.pressed
            NumberAnimation { duration: 50 }
        }
    }
}
