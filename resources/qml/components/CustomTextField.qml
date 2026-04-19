import QtQuick 2.15
import QtQuick.Controls 2.15

// Dark-themed text field with rounded corners.
TextField {
    id: root

    implicitHeight: 36
    implicitWidth:  160

    color:           "white"
    font.pixelSize:  13
    leftPadding:     10
    verticalAlignment: TextInput.AlignVCenter
    placeholderTextColor: "#636366"

    background: Rectangle {
        color:        "#2C2C2E"
        radius:       8
        border.color: root.activeFocus ? "#7B1FA2" : "#3A3A3C"
        border.width: 1

        Behavior on border.color {
            ColorAnimation { duration: 150 }
        }
    }
}
