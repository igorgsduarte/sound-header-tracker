import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "components"

// Main application window — frameless, dark, always visible.
ApplicationWindow {
    id: root

    width:          380
    height:         460
    visible:        true
    flags:          Qt.Window | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    color:          "transparent"
    title:          "Sound Header Tracker"

    // Config window is opened as an overlay when gear is clicked or on first run.
    ConfigWindow {
        id: configWindow
    }

    // Open config panel on startup if no device is configured.
    Component.onCompleted: {
        if (!appBridge.configValid) {
            configWindow.open()
        }
    }

    // Outer container
    Rectangle {
        id: container
        anchors.fill: parent
        radius:       15
        color:        "#111111"
        border.color: "#2C2C2E"
        border.width: 1
        clip:         true

        // ── Header ────────────────────────────────────────────────────────────
        RowLayout {
            id: header
            anchors {
                top:   parent.top
                left:  parent.left
                right: parent.right
                margins: 12
            }
            height: 48
            spacing: 8

            // Power / toggle button
            IconButton {
                id: powerBtn
                implicitWidth:  36
                implicitHeight: 36
                isActive:       appBridge.processingEnabled
                activeColor:    "#7B1FA2"
                inactiveColor:  "#1C1C1E"
                iconText:       "⏻"
                onClicked:      appBridge.toggleProcessing()

                ToolTip.visible:  hovered
                ToolTip.text:     appBridge.processingEnabled ? "Disable processing" : "Enable processing"
                ToolTip.delay:    600
            }

            // Title
            Text {
                Layout.fillWidth: true
                text:             "SOUND HEADER TRACKER"
                color:            "white"
                font.pixelSize:   13
                font.weight:      Font.Medium
                font.letterSpacing: 1.2
                horizontalAlignment: Text.AlignHCenter
            }

            // Close button
            IconButton {
                implicitWidth:  36
                implicitHeight: 36
                iconText:       "×"
                onClicked:      Qt.quit()

                ToolTip.visible: hovered
                ToolTip.text:    "Close"
                ToolTip.delay:   600
            }
        }

        // Draggable title bar area
        MouseArea {
            anchors {
                top:   parent.top
                left:  parent.left
                right: parent.right
            }
            height: header.height
            property point startPos

            onPressed:  startPos = Qt.point(mouseX, mouseY)
            onPositionChanged: {
                root.x += mouseX - startPos.x
                root.y += mouseY - startPos.y
            }
        }

        // ── Canvas area ───────────────────────────────────────────────────────
        Rectangle {
            id: canvasArea
            anchors {
                top:        header.bottom
                left:       parent.left
                right:      parent.right
                bottom:     footer.top
                topMargin:  4
                leftMargin: 12
                rightMargin: 12
                bottomMargin: 8
            }
            color:  "#000000"
            radius: 12

            VisualizationCanvas {
                anchors.fill: parent
            }

            // Settings gear button — top-right of canvas
            IconButton {
                anchors {
                    top:   parent.top
                    right: parent.right
                    margins: 8
                }
                implicitWidth:  32
                implicitHeight: 32
                iconSource:     "qrc:/SHT/src/assets/Settings-icon.png"
                iconText:       "⚙"
                onClicked:      configWindow.open()

                ToolTip.visible: hovered
                ToolTip.text:    "Settings"
                ToolTip.delay:   600
            }
        }

        // ── Footer — mode toggle ──────────────────────────────────────────────
        SegmentedControl {
            id: footer
            anchors {
                bottom:       parent.bottom
                horizontalCenter: parent.horizontalCenter
                bottomMargin: 14
            }
            options:       ["Music", "Game"]
            selectedIndex: appBridge.activeMode === "game" ? 1 : 0

            onSegmentSelected: function(idx) {
                appBridge.setMode(idx === 0 ? "music" : "game")
            }
        }
    }
}
