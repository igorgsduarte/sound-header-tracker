import QtQuick 2.15
import QtQuick.Controls 2.15

// Reusable icon button with active/inactive colour states and hover animation.
AbstractButton {
    id: root

    property color activeColor:   "#7B1FA2"
    property color inactiveColor: "#1C1C1E"
    property bool  isActive:      false
    property alias iconSource:    icon.source
    property alias iconText:      label.text

    implicitWidth:  36
    implicitHeight: 36

    background: Rectangle {
        radius:  root.implicitHeight / 2
        color:   root.isActive ? root.activeColor : root.inactiveColor
        opacity: root.hovered ? 0.85 : 1.0

        Behavior on opacity {
            NumberAnimation { duration: 120 }
        }

        Behavior on color {
            ColorAnimation { duration: 150 }
        }
    }

    contentItem: Item {
        anchors.fill: parent

        Image {
            id: icon
            anchors.centerIn: parent
            width:  20
            height: 20
            visible: source.toString().length > 0
            fillMode: Image.PreserveAspectFit
        }

        Text {
            id: label
            anchors.centerIn: parent
            visible: icon.source.toString().length === 0
            color:   "white"
            font.pixelSize: 18
        }
    }
}
