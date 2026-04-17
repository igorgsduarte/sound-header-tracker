import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "components"

// SplashOverlay — displayed during startup validation.
// Shown when bridge.appState is "loading" or "validating".
// Hidden when the state transitions to "ready", "error", "guided-setup", or "safe-mode".
Rectangle {
    id: root

    property var bridge

    visible: bridge.appState === "loading" || bridge.appState === "validating"
    opacity: visible ? 1.0 : 0.0

    Behavior on opacity {
        NumberAnimation { duration: 300; easing.type: Easing.InOutQuad }
    }

    color: "#121214"
    radius: 15

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 20
        width: parent.width * 0.75

        // App name
        Text {
            Layout.alignment: Qt.AlignHCenter
            text:           "SOUND HEADER TRACKER"
            color:          "#FFFFFF"
            font.pixelSize: 15
            font.weight:    Font.Medium
            font.letterSpacing: 1.5
        }

        // Animated spinner — three dots pulsing in sequence
        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            Repeater {
                model: 3
                delegate: Rectangle {
                    width:  8
                    height: 8
                    radius: 4
                    color:  "#7B1FA2"
                    opacity: 0.3

                    SequentialAnimation on opacity {
                        loops: Animation.Infinite
                        PauseAnimation      { duration: index * 200 }
                        NumberAnimation     { to: 1.0; duration: 300 }
                        NumberAnimation     { to: 0.3; duration: 300 }
                        PauseAnimation      { duration: (2 - index) * 200 }
                    }
                }
            }
        }

        // Status label
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: {
                if (bridge.appState === "validating") return "Validating dependencies…"
                return "Initialising…"
            }
            color:          "#8E8E93"
            font.pixelSize: 11
        }

        // Error / warning (shown when lastError is set during validation)
        Text {
            Layout.fillWidth: true
            visible:    bridge.lastError !== ""
            text:       bridge.lastError
            color:      "#FFCDD2"
            font.pixelSize: 10
            wrapMode:   Text.WordWrap
            lineHeight: 1.3
            horizontalAlignment: Text.AlignHCenter
        }
    }
}
