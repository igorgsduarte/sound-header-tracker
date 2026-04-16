import QtQuick 2.15
import QtQuick.Controls 2.15

// Two-option segmented control (e.g. Music / Game).
// Usage: SegmentedControl { options: ["Music", "Game"]; onSelectedIndexChanged: ... }
Item {
    id: root

    property var    options:       ["Music", "Game"]
    property int    selectedIndex: 0

    signal segmentSelected(int index)

    implicitWidth:  180
    implicitHeight: 36

    Rectangle {
        anchors.fill: parent
        radius:       height / 2
        color:        "#1C1C1E"

        // Sliding pill
        Rectangle {
            id: pill
            width:  parent.width / 2
            height: parent.height - 4
            radius: height / 2
            color:  "white"
            x:      root.selectedIndex * (parent.width / 2) + 2
            y:      2

            Behavior on x {
                NumberAnimation { duration: 200; easing.type: Easing.InOutQuad }
            }
        }

        Row {
            anchors.fill: parent

            Repeater {
                model: root.options

                delegate: Item {
                    width:  root.width / root.options.length
                    height: root.height

                    Text {
                        anchors.centerIn: parent
                        text:      modelData
                        color:     index === root.selectedIndex ? "#111111" : "#8E8E93"
                        font.pixelSize: 13
                        font.weight:    index === root.selectedIndex ? Font.Medium : Font.Normal

                        Behavior on color {
                            ColorAnimation { duration: 200 }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            root.selectedIndex = index
                            root.segmentSelected(index)
                        }
                    }
                }
            }
        }
    }
}
