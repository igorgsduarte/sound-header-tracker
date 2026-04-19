import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Qt.labs.platform 1.1 as Platform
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

    // Hide to tray instead of quitting when minimizeToTray is enabled.
    onClosing: function(close) {
        if (bridge.minimizeToTray) {
            close.accepted = false
            root.hide()
        } else {
            Qt.quit()
        }
    }

    // In production: appBridge is a C++ context property injected by QtQmlAppShell.
    // In design mode: DesignMain.qml sets this property to a MockAppBridge instance.
    property var bridge: appBridge

    // Config panel (slide-up overlay, replaces Popup).
    // Do NOT use anchors.fill — ConfigWindow controls its own y for the slide animation.
    ConfigWindow {
        id: configWindow
        bridge: root.bridge
        parent: container
        width:  container.width
        height: container.height
    }

    // Setup wizard (full-screen overlay, shown on first run or via button).
    // Do NOT use anchors.fill — SetupWizard controls its own y for the slide animation.
    SetupWizard {
        id: setupWizard
        bridge: root.bridge
        parent: container
        width:  container.width
        height: container.height
    }

    // Splash/validation overlay — covers the whole window during startup checks.
    SplashOverlay {
        id: splashOverlay
        bridge: root.bridge
        parent: container
        anchors.fill: parent
        z: 20
    }

    // Open setup wizard on startup if no device is configured, or if the state
    // machine detected blocking issues and transitioned to GuidedSetup.
    Component.onCompleted: {
        if (!bridge.configValid || bridge.appState === "guided-setup") {
            setupWizard.open()
        }
    }

    // React to runtime state transitions (e.g. safe-mode after a pipeline crash).
    Connections {
        target: bridge
        function onAppStateChanged() {
            if (bridge.appState === "guided-setup") {
                setupWizard.open()
            }
        }
    }

    // Outer container
    Rectangle {
        id: container
        anchors.fill: parent
        radius:       15
        color:        "#121214"
        border.color: "#3A3A3C"
        border.width: 1
        clip:         true

        // ── Error banner ──────────────────────────────────────────────────────
        Rectangle {
            id: errorBanner
            visible:  bridge.lastError !== ""
            anchors {
                top:   parent.top
                left:  parent.left
                right: parent.right
            }
            height:  visible ? errorBannerContent.implicitHeight + 16 : 0
            color:   "#3B1010"
            radius:  15
            z:       10

            // Clip bottom corners so they square off against the content below.
            Rectangle {
                anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
                height: parent.radius
                color:  parent.color
            }

            RowLayout {
                id: errorBannerContent
                anchors {
                    left:   parent.left
                    right:  parent.right
                    top:    parent.top
                    margins: 10
                }
                spacing: 8

                Text {
                    text:             "⚠"
                    color:            "#FF5252"
                    font.pixelSize:   14
                }

                Text {
                    Layout.fillWidth: true
                    text:             bridge.lastError
                    color:            "#FFCDD2"
                    font.pixelSize:   11
                    wrapMode:         Text.WordWrap
                    lineHeight:       1.3
                }

                // Dismiss button
                Text {
                    text:           "×"
                    color:          "#FF5252"
                    font.pixelSize: 16

                    MouseArea {
                        anchors.fill: parent
                        onClicked:    bridge.dismissError()
                    }
                }
            }
        }

        // ── Header ────────────────────────────────────────────────────────────
        RowLayout {
            id: header
            anchors {
                top:   errorBanner.visible ? errorBanner.bottom : parent.top
                left:  parent.left
                right: parent.right
                margins: 12
            }
            height: 48
            spacing: 8

            // Power / toggle button — enables/disables audio processing
            IconButton {
                id: powerBtn
                implicitWidth:  36
                implicitHeight: 36
                isActive:       bridge.processingEnabled
                activeColor:    "#7B1FA2"
                inactiveColor:  "#1C1C1E"
                iconText:       "⏻"
                enabled:        bridge.canEnableProcessing || bridge.processingEnabled
                opacity:        enabled ? 1.0 : 0.4
                onClicked:      bridge.toggleProcessing()

                ToolTip.visible:  hovered
                ToolTip.text:     bridge.processingEnabled
                                      ? "Stop audio processing"
                                      : (bridge.canEnableProcessing
                                             ? "Start audio processing"
                                             : "Configure devices first (open Settings)")
                ToolTip.delay:    400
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
                onClicked:      root.close()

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
                bottom:     statusRow.top
                topMargin:  4
                leftMargin: 12
                rightMargin: 12
                bottomMargin: 4
            }
            color:  "#000000"
            radius: 12

            VisualizationCanvas {
                anchors.fill: parent
                anchors.margins: 10
                bridge: root.bridge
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
                iconSource:     "qrc:/SHT/resources/assets/Settings-icon.png"
                iconText:       "⚙"
                onClicked:      configWindow.open()

                ToolTip.visible: hovered
                ToolTip.text:    "Settings"
                ToolTip.delay:   600
            }

            // Setup guide button — top-left of canvas
            IconButton {
                anchors {
                    top:   parent.top
                    left:  parent.left
                    margins: 8
                }
                implicitWidth:  32
                implicitHeight: 32
                iconText:       "?"
                onClicked:      setupWizard.open()

                ToolTip.visible: hovered
                ToolTip.text:    "Setup Guide"
                ToolTip.delay:   600
            }

            // Tracking status indicator — bottom-left of canvas
            Rectangle {
                anchors {
                    bottom:       parent.bottom
                    left:         parent.left
                    margins:      8
                    bottomMargin: 6
                }
                color: "#0F0F10CC"
                radius: 8
                implicitWidth: trackingControls.implicitWidth + 10
                implicitHeight: trackingControls.implicitHeight + 4

                Row {
                    id: trackingControls
                    anchors.centerIn: parent
                    spacing: 4

                    // Tracking toggle button
                    IconButton {
                        id: trackingBtn
                        implicitWidth:  26
                        implicitHeight: 26
                        isActive:       bridge.trackingEnabled
                        activeColor:    "#1C4A1C"
                        inactiveColor:  "#1C1C1E"
                        iconText:       "⊕"
                        onClicked:      bridge.toggleTracking()

                        ToolTip.visible: hovered
                        ToolTip.text:    bridge.trackingEnabled ? "Disable head tracking" : "Enable head tracking"
                        ToolTip.delay:   400
                    }

                    // Tracker connection dot
                    Rectangle {
                        width:  8
                        height: 8
                        radius: 4
                        anchors.verticalCenter: parent.verticalCenter
                        color: {
                            if (!bridge.pipelineRunning || !bridge.trackingEnabled) return "#555555"
                            if (bridge.trackerQuality === "green") return "#4CAF50"
                            if (bridge.trackerQuality === "yellow") return "#FFC107"
                            return "#FF5252"
                        }

                        ToolTip.visible: hoverHandler.hovered
                        ToolTip.text: {
                            if (!bridge.pipelineRunning) return "Start audio processing first"
                            if (!bridge.trackingEnabled) return "Head tracking disabled"
                            if (bridge.trackerQuality === "green")
                                return "OpenTrack stable (" + bridge.trackerUpdateRateHz.toFixed(1) + " Hz)"
                            if (bridge.trackerQuality === "yellow")
                                return "OpenTrack unstable (" + bridge.trackerUpdateRateHz.toFixed(1) + " Hz)"
                            return "OpenTrack missing/low-rate (" + bridge.trackerUpdateRateHz.toFixed(1) + " Hz)"
                        }
                        ToolTip.delay:   400

                        HoverHandler { id: hoverHandler }
                    }
                }
            }

            // Tracker-loss warning badge
            Rectangle {
                anchors {
                    top:              parent.top
                    horizontalCenter: parent.horizontalCenter
                    topMargin:        8
                }
                visible:        bridge.pipelineRunning && bridge.trackingEnabled && bridge.trackerQuality === "red"
                color:          "#0F0F10D0"
                radius:         8
                border.width:   1
                border.color:   bridge.trackerUpdateRateHz > 0.0 ? "#FFC107" : "#FF5252"
                implicitWidth:  warningText.implicitWidth + 12
                implicitHeight: warningText.implicitHeight + 4

                Text {
                    id: warningText
                    anchors.centerIn: parent
                    text: bridge.trackerUpdateRateHz > 0.0
                        ? "OpenTrack rate low (" + bridge.trackerUpdateRateHz.toFixed(1) + " Hz)"
                        : "OpenTrack not detected — head-locked"
                    color: bridge.trackerUpdateRateHz > 0.0 ? "#FFC107" : "#FF5252"
                    font.pixelSize: 9
                }
            }

            // Pipeline running indicator — bottom-right
            Rectangle {
                anchors {
                    bottom:       parent.bottom
                    right:        parent.right
                    margins:      8
                    bottomMargin: 6
                }
                width:  22
                height: 22
                radius: 8
                color: "#0F0F10CC"

                Rectangle {
                    anchors.centerIn: parent
                    width:  8
                    height: 8
                    radius: 4
                    color: bridge.pipelineRunning ? "#4CAF50" : "#555555"
                }

                ToolTip.visible: pipelineHover.hovered
                ToolTip.text:    bridge.pipelineRunning ? "Audio pipeline running" : "Audio pipeline stopped"
                ToolTip.delay:   400

                HoverHandler { id: pipelineHover }
            }
        }

        // ── Status row (DSP latency / dropout counter) ────────────────────────
        // Fixed height so canvasArea doesn't resize when pipeline starts/stops.
        Item {
            id: statusRow
            anchors {
                bottom: footer.top
                left:   parent.left
                right:  parent.right
                bottomMargin: 2
            }
            height: 18
            opacity: bridge.pipelineRunning ? 1.0 : 0.0

            Text {
                anchors.centerIn: parent
                text: "DSP: " + bridge.dspLatencyMs.toFixed(2) + " ms (" + bridge.dspLoadPercent.toFixed(0)
                      + "%) \u2014 Dropouts: " + bridge.dropoutCount
                color: bridge.dspLoadPercent > 100
                           ? "#FF5252"
                           : ((bridge.dspLoadPercent > 80 || bridge.dropoutCount > 0) ? "#FFC107" : "#8E8E93")
                font.pixelSize: 10
                font.family: "monospace"
                width: parent.width - 20
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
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
            selectedIndex: bridge.activeMode === "game" ? 1 : 0

            onSegmentSelected: function(idx) {
                bridge.setMode(idx === 0 ? "music" : "game")
            }
        }
    }

    // ── System tray icon ──────────────────────────────────────────────────────
    Platform.SystemTrayIcon {
        id: trayIcon
        visible: bridge.minimizeToTray
        icon.source: "qrc:/SHT/resources/assets/active-icon.png"
        tooltip: "Sound Header Tracker"

        onActivated: function(reason) {
            if (reason === Platform.SystemTrayIcon.Trigger ||
                reason === Platform.SystemTrayIcon.DoubleClick) {
                root.visible ? root.hide() : root.show()
            }
        }

        menu: Platform.Menu {
            Platform.MenuItem {
                text: root.visible ? "Ocultar" : "Mostrar"
                onTriggered: root.visible ? root.hide() : root.show()
            }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: bridge.processingEnabled ? "⏹ Parar Processamento" : "▶ Iniciar Processamento"
                onTriggered: bridge.toggleProcessing()
            }
            Platform.MenuItem {
                text: "⊕  Centralizar Áudio"
                onTriggered: bridge.zeroTracker()
            }
            Platform.MenuSeparator {}
            Platform.MenuItem {
                text: "Sair"
                onTriggered: Qt.quit()
            }
        }
    }
}
