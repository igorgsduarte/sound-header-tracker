import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Qt.labs.platform 1.1 as Platform
import "components"

// Settings / configuration panel — slides up over MainWindow.
// Not a Popup: it is a full-size Item that animates in from the bottom.
Item {
    id: root

    // Starts hidden below the parent; slides up to y:0 when opened.
    y: parent ? parent.height : height
    visible: y < (parent ? parent.height : height)

    Behavior on y {
        NumberAnimation { duration: 280; easing.type: Easing.OutCubic }
    }

    // In production: appBridge context property from C++.
    // In design mode: set by MainWindow which receives it from DesignMain.qml.
    property var bridge: appBridge

    function open()  { root.y = 0 }
    function close() { root.y = parent ? parent.height : height }

    // ── Background ─────────────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        color:        "#121214"
        radius:       15
        border.color: "#3A3A3C"
        border.width: 1
    }

    // ── Content ─────────────────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill:    parent
        anchors.margins: 16
        spacing:         12

        // ── Header ──────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Back / save button
            IconButton {
                implicitWidth:  36
                implicitHeight: 36
                iconText:       "←"
                onClicked: {
                    bridge.saveConfig()
                    root.close()
                }

                ToolTip.visible: hovered
                ToolTip.text:    "Save and go back"
                ToolTip.delay:   400
            }

            Text {
                Layout.fillWidth: true
                text:             "Settings"
                color:            "white"
                font.pixelSize:   15
                font.weight:      Font.Medium
                horizontalAlignment: Text.AlignHCenter
            }

            // Close without saving
            IconButton {
                implicitWidth:  36
                implicitHeight: 36
                iconText:       "×"
                onClicked:      root.close()

                ToolTip.visible: hovered
                ToolTip.text:    "Close without saving"
                ToolTip.delay:   400
            }
        }

        // ── Body ────────────────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth:  true
            Layout.fillHeight: true
            color:             "#1C1C1E"
            radius:            10

            Flickable {
                anchors.fill:       parent
                anchors.margins:    12
                contentHeight:      formLayout.implicitHeight
                clip:               true

                ColumnLayout {
                    id: formLayout
                    width:   parent.width
                    spacing: 14

                    // Input device (virtual cable capture)
                    Text { text: "Input device (virtual cable / game audio capture)"; color: "#8E8E93"; font.pixelSize: 12 }
                    CustomComboBox {
                        id: inputDeviceCombo
                        Layout.fillWidth: true
                        model: bridge.availableDevices
                        currentIndex: bridge.inputDeviceIndex >= 0
                                      ? bridge.inputDeviceIndex : 0
                        onCurrentIndexChanged: bridge.setInputDevice(currentIndex)
                    }

                    // Output device
                    Text { text: "Output device (headphones)"; color: "#8E8E93"; font.pixelSize: 12 }
                    CustomComboBox {
                        id: deviceCombo
                        Layout.fillWidth: true
                        model: bridge.availableDevices
                        currentIndex: bridge.outputDeviceIndex >= 0
                                      ? bridge.outputDeviceIndex : 0
                        onCurrentIndexChanged: bridge.setOutputDevice(currentIndex)
                    }

                    // Sample rate + Buffer size
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "Sample rate"; color: "#8E8E93"; font.pixelSize: 12 }
                            CustomComboBox {
                                id: sampleRateCombo
                                Layout.fillWidth: true
                                model: ["44100", "48000", "88200", "96000"]
                                currentIndex: {
                                    const v = String(Math.round(bridge.sampleRate))
                                    const idx = model.indexOf(v)
                                    return idx >= 0 ? idx : 1
                                }
                                onCurrentIndexChanged: bridge.setSampleRate(
                                    parseFloat(model[currentIndex]))
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "Buffer size"; color: "#8E8E93"; font.pixelSize: 12 }
                            CustomComboBox {
                                id: bufferCombo
                                Layout.fillWidth: true
                                model: ["64", "128", "256", "512"]
                                currentIndex: {
                                    const v = String(bridge.bufferSize)
                                    const idx = model.indexOf(v)
                                    return idx >= 0 ? idx : 0
                                }
                                onCurrentIndexChanged: bridge.setBufferSize(
                                    parseInt(model[currentIndex]))
                            }
                        }
                    }

                    // WASAPI Exclusive Mode toggle
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Switch {
                            id: exclusiveOutputSwitch
                            checked: bridge.exclusiveOutput
                            onToggled: bridge.setExclusiveOutput(checked)

                            contentItem: Text {
                                text: "WASAPI Exclusive Mode"
                                color: exclusiveOutputSwitch.checked ? "#A78BFA" : "#8E8E93"
                                font.pixelSize: 14
                                leftPadding: exclusiveOutputSwitch.indicator.width + 8
                                verticalAlignment: Text.AlignVCenter
                            }

                            ToolTip.visible: hovered
                            ToolTip.delay:   600
                            ToolTip.text:    "Removes output from Windows mixer — prevents feedback loop.\n" +
                                             "Requires headphones as a dedicated output device.\n" +
                                             "Falls back to shared mode if the hardware rejects exclusive access."
                        }
                    }

                    // Near-Field Attenuation toggle (BRT binaural)
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Switch {
                            id: nearFieldSwitch
                            checked: bridge.nearFieldEnabled
                            onToggled: bridge.setNearFieldEnabled(checked)

                            contentItem: Text {
                                text: "Near-Field Attenuation"
                                color: nearFieldSwitch.checked ? "#A78BFA" : "#8E8E93"
                                font.pixelSize: 14
                                leftPadding: nearFieldSwitch.indicator.width + 8
                                verticalAlignment: Text.AlignVCenter
                            }

                            ToolTip.visible: hovered
                            ToolTip.delay:   600
                            ToolTip.text:    "Enables distance-based ILD compensation for sources at ~0.70 m.\n" +
                                             "Applies only when BRT binaural engine is active (Games mode).\n" +
                                             "Requires pipeline restart to take effect."
                        }
                    }

                    // Head Circumference (ITD model)
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            text: "Head Circumference"
                            color: "#8E8E93"
                            font.pixelSize: 14
                            Layout.fillWidth: true
                            verticalAlignment: Text.AlignVCenter

                            ToolTip.visible: hovered
                            ToolTip.delay:   600
                            ToolTip.text:    "Listener head circumference (cm) used for ITD Woodworth model.\n" +
                                             "Average adult: ~57 cm. Range 50–65 cm.\n" +
                                             "Applies only in BRT Games mode. Requires pipeline restart."
                        }

                        SpinBox {
                            id: headCircumferenceSpinBox
                            from: 50
                            to: 65
                            value: Math.round(bridge.headCircumferenceCm)
                            stepSize: 1
                            editable: true
                            onValueModified: bridge.setHeadCircumferenceCm(value)

                            contentItem: TextInput {
                                text: headCircumferenceSpinBox.displayText + " cm"
                                font.pixelSize: 13
                                color: "#FFFFFF"
                                horizontalAlignment: Qt.AlignHCenter
                                verticalAlignment: Qt.AlignVCenter
                                readOnly: !headCircumferenceSpinBox.editable
                                inputMethodHints: Qt.ImhDigitsOnly
                            }
                        }
                    }

                    // ITD Simulation toggle (BRT binaural)
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Switch {
                            id: itdSwitch
                            checked: bridge.itdEnabled
                            onToggled: bridge.setItdEnabled(checked)

                            contentItem: Text {
                                text: "ITD Simulation"
                                color: itdSwitch.checked ? "#A78BFA" : "#8E8E93"
                                font.pixelSize: 14
                                leftPadding: itdSwitch.indicator.width + 8
                                verticalAlignment: Text.AlignVCenter
                            }

                            ToolTip.visible: hovered
                            ToolTip.delay:   600
                            ToolTip.text:    "Enables Interaural Time Difference (ITD) simulation.\n" +
                                             "When on, BRT applies the Woodworth spherical-head ITD model.\n" +
                                             "Disable to reduce CPU at the cost of localisation accuracy.\n" +
                                             "Applies only in BRT Games mode. Requires pipeline restart."
                        }
                    }

                    // HRTF Quality Mode (interpolation toggle)
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Text {
                            text: "Qualidade HRTF"
                            color: "#8E8E93"
                            font.pixelSize: 12
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Repeater {
                                model: ["Alta Qualidade", "Alta Performance"]
                                delegate: Rectangle {
                                    property bool isSelected: (index === 0) === bridge.hrtfInterpolationEnabled
                                    height: 32
                                    radius: 6
                                    Layout.fillWidth: true
                                    color: isSelected ? "#A78BFA" : "#2C2C2E"
                                    border.color: isSelected ? "#A78BFA" : "#3C3C3E"
                                    border.width: 1

                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData
                                        color: parent.isSelected ? "#FFFFFF" : "#8E8E93"
                                        font.pixelSize: 12
                                        font.weight: parent.isSelected ? Font.Medium : Font.Normal
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: bridge.setHrtfInterpolationEnabled(index === 0)
                                    }

                                    ToolTip.visible: containsMouse
                                    ToolTip.delay:   600
                                    ToolTip.text:    index === 0
                                        ? "Alta Qualidade: HRTF interpolation ativa.\nTransições suaves entre ângulos de medição. Maior uso de CPU."
                                        : "Alta Performance: HRTF interpolation desativada.\nMenor uso de CPU; leves artefatos tímbricos em movimentos rápidos."

                                    property bool containsMouse: false
                                    HoverHandler { onHoveredChanged: parent.containsMouse = hovered }
                                }
                            }
                        }
                    }

                    // Tracker host + port
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "Tracker host"; color: "#8E8E93"; font.pixelSize: 12 }
                            CustomTextField {
                                id: hostField
                                Layout.fillWidth: true
                                text: bridge.trackerHost
                                placeholderText: "127.0.0.1"
                                onEditingFinished: bridge.setTrackerHost(text)
                            }
                        }

                        ColumnLayout {
                            width: 80
                            Text { text: "Port"; color: "#8E8E93"; font.pixelSize: 12 }
                            CustomTextField {
                                id: portField
                                width: 80
                                text: String(bridge.trackerPort)
                                placeholderText: "4242"
                                inputMethodHints: Qt.ImhDigitsOnly
                                onEditingFinished: bridge.setTrackerPort(parseInt(text) || 4242)
                            }
                        }
                    }

                    // HRTF file
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        Text { text: "HRTF file"; color: "#8E8E93"; font.pixelSize: 12 }

                        Item { Layout.fillWidth: true }

                        // Fallback indicator
                        Text {
                            visible: bridge.hrtfUsingFallback
                            text:    "Using synthetic fallback"
                            color:   "#FFC107"
                            font.pixelSize: 10
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        CustomTextField {
                            id: hrtfField
                            Layout.fillWidth: true
                            text: bridge.hrtfPath
                            placeholderText: "Path to .sofa file… (optional)"
                            onEditingFinished: bridge.setHrtfPath(text)
                        }

                        Button {
                            text: "Browse…"
                            onClicked: hrtfDialog.open()

                            background: Rectangle {
                                color:        hovered ? "#3A3A3C" : "#2C2C2E"
                                radius:       8
                                border.color: "#3A3A3C"
                                border.width: 1
                            }

                            contentItem: Text {
                                text:  parent.text
                                color: "white"
                                font.pixelSize: 13
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment:   Text.AlignVCenter
                            }
                        }
                    }

                    // Synthetic HRTF note
                    Text {
                        visible:        bridge.hrtfUsingFallback
                        Layout.fillWidth: true
                        wrapMode:       Text.WordWrap
                        text:           "No HRTF file selected. A built-in synthetic HRTF will be used. " +
                                        "For best results, download a SOFA file from sofacoustics.org."
                        color:          "#8E8E93"
                        font.pixelSize: 11
                    }

                    // Smoothing factor
                    Text { text: "Smoothing factor"; color: "#8E8E93"; font.pixelSize: 12 }
                    CustomSlider {
                        id: smoothSlider
                        Layout.fillWidth: true
                        value: bridge.smoothingFactor
                        onMoved: bridge.setSmoothingFactor(value)
                    }

                    // ── Centralizar Áudio ─────────────────────────────────────
                    Item { Layout.preferredHeight: 4 }

                    Text {
                        text: "Head Tracking"
                        color: "#8E8E93"
                        font.pixelSize: 12
                        font.weight: Font.Medium
                    }

                    // Zero / centre button
                    Button {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        text: "⊕  Centralizar Áudio"

                        background: Rectangle {
                            color:        parent.hovered ? "#3A3A3C" : "#2C2C2E"
                            radius:       8
                            border.color: "#3A3A3C"
                            border.width: 1
                        }

                        contentItem: Text {
                            text:  parent.text
                            color: "#7B1FA2"
                            font.pixelSize: 12
                            font.weight:    Font.Medium
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment:   Text.AlignVCenter
                        }

                        onClicked: bridge.zeroTracker()

                        ToolTip.visible: hovered
                        ToolTip.delay:   400
                        ToolTip.text:    "Set current head orientation as centre (0°, 0°, 0°)"
                    }

                    // Return-to-centre timing
                    Text {
                        text: "Tempo para Centralizar (ms)"
                        color: "#8E8E93"
                        font.pixelSize: 10
                        font.weight: Font.Medium
                        topPadding: 4
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        ColumnLayout {
                            spacing: 2
                            Text { text: "Timeout perda (ms)"; color: "#8E8E93"; font.pixelSize: 10 }
                            SpinBox {
                                id: lossTimeoutSpinBox
                                from: 100; to: 5000; stepSize: 50
                                value: bridge.trackerLossTimeoutMs
                                editable: true
                                onValueModified: bridge.setTrackerLossTimeoutMs(value)

                                contentItem: TextInput {
                                    text: lossTimeoutSpinBox.textFromValue(lossTimeoutSpinBox.value, lossTimeoutSpinBox.locale)
                                    color: "#FFFFFF"; font.pixelSize: 12
                                    horizontalAlignment: Qt.AlignHCenter
                                    verticalAlignment: Qt.AlignVCenter
                                    readOnly: !lossTimeoutSpinBox.editable
                                    validator: lossTimeoutSpinBox.validator
                                }
                                background: Rectangle { color: "#2C2C2E"; radius: 6; border.color: "#3A3A3C"; border.width: 1 }
                                up.indicator: null; down.indicator: null
                            }
                        }

                        ColumnLayout {
                            spacing: 2
                            Text { text: "Duração retorno (ms)"; color: "#8E8E93"; font.pixelSize: 10 }
                            SpinBox {
                                id: returnToNeutralSpinBox
                                from: 200; to: 10000; stepSize: 100
                                value: bridge.trackerReturnToNeutralMs
                                editable: true
                                onValueModified: bridge.setTrackerReturnToNeutralMs(value)

                                contentItem: TextInput {
                                    text: returnToNeutralSpinBox.textFromValue(returnToNeutralSpinBox.value, returnToNeutralSpinBox.locale)
                                    color: "#FFFFFF"; font.pixelSize: 12
                                    horizontalAlignment: Qt.AlignHCenter
                                    verticalAlignment: Qt.AlignVCenter
                                    readOnly: !returnToNeutralSpinBox.editable
                                    validator: returnToNeutralSpinBox.validator
                                }
                                background: Rectangle { color: "#2C2C2E"; radius: 6; border.color: "#3A3A3C"; border.width: 1 }
                                up.indicator: null; down.indicator: null
                            }
                        }
                    }

                    // Live tracking indicator grid
                    Rectangle {
                        Layout.fillWidth: true
                        color: "#1C1C1E"
                        radius: 8
                        border.color: "#3A3A3C"
                        border.width: 1
                        implicitHeight: trackGrid.implicitHeight + 16

                        GridLayout {
                            id: trackGrid
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                            columns: 3
                            columnSpacing: 12
                            rowSpacing: 4

                            // Row 1: Yaw, Pitch, Roll
                            Text { text: "Yaw";   color: "#8E8E93"; font.pixelSize: 10 }
                            Text { text: "Pitch"; color: "#8E8E93"; font.pixelSize: 10 }
                            Text { text: "Roll";  color: "#8E8E93"; font.pixelSize: 10 }

                            Text {
                                text: bridge.trackYaw.toFixed(1) + "°"
                                color: "#CCCCCC"; font.pixelSize: 11; font.family: "monospace"
                            }
                            Text {
                                text: bridge.trackPitch.toFixed(1) + "°"
                                color: "#CCCCCC"; font.pixelSize: 11; font.family: "monospace"
                            }
                            Text {
                                text: bridge.trackRoll.toFixed(1) + "°"
                                color: "#CCCCCC"; font.pixelSize: 11; font.family: "monospace"
                            }

                            // Row 2: X, Y, Z
                            Text { text: "X (cm)"; color: "#8E8E93"; font.pixelSize: 10 }
                            Text { text: "Y (cm)"; color: "#8E8E93"; font.pixelSize: 10 }
                            Text { text: "Z (cm)"; color: "#8E8E93"; font.pixelSize: 10 }

                            Text {
                                text: bridge.trackX.toFixed(1)
                                color: "#CCCCCC"; font.pixelSize: 11; font.family: "monospace"
                            }
                            Text {
                                text: bridge.trackY.toFixed(1)
                                color: "#CCCCCC"; font.pixelSize: 11; font.family: "monospace"
                            }
                            Text {
                                text: bridge.trackZ.toFixed(1)
                                color: "#CCCCCC"; font.pixelSize: 11; font.family: "monospace"
                            }
                        }
                    }

                    // ── Diagnostics ──────────────────────────────────────────
                    Item { Layout.preferredHeight: 6 }

                    Text {
                        text: "Diagnostics"
                        color: "#8E8E93"
                        font.pixelSize: 12
                        font.weight: Font.Medium
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        color: "#1C1C1E"
                        radius: 8
                        border.color: "#3A3A3C"
                        border.width: 1
                        implicitHeight: diagCol.implicitHeight + 16

                        ColumnLayout {
                            id: diagCol
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                            spacing: 6

                            // Virtual device
                            RowLayout {
                                spacing: 6
                                Text {
                                    text: bridge.virtualDeviceStatus === "ok" ? "✓" : "✗"
                                    color: bridge.virtualDeviceStatus === "ok" ? "#4CAF50" : "#FF5252"
                                    font.pixelSize: 13
                                    font.weight: Font.Bold
                                }
                                Text {
                                    text: {
                                        if (bridge.virtualDeviceStatus === "ok")
                                            return "Virtual audio cable detected"
                                        if (bridge.virtualDeviceStatus === "insufficient-channels")
                                            return "Virtual cable has insufficient channels (< 8ch)"
                                        return "Virtual audio cable not found"
                                    }
                                    color: "#CCCCCC"; font.pixelSize: 11
                                }
                            }

                            // Pipeline running
                            RowLayout {
                                spacing: 6
                                Text {
                                    text: bridge.pipelineRunning ? "✓" : "✗"
                                    color: bridge.pipelineRunning ? "#4CAF50" : "#FFC107"
                                    font.pixelSize: 13; font.weight: Font.Bold
                                }
                                Text {
                                    text: bridge.pipelineRunning
                                          ? "Audio pipeline running"
                                          : "Pipeline stopped (press ⏻ to start)"
                                    color: "#CCCCCC"; font.pixelSize: 11
                                }
                            }

                            // Tracker
                            RowLayout {
                                spacing: 6
                                Text {
                                    text: bridge.trackerReceivingData ? "✓" : "○"
                                    color: bridge.trackerReceivingData ? "#4CAF50" : "#FFC107"
                                    font.pixelSize: 13; font.weight: Font.Bold
                                }
                                Text {
                                    text: bridge.trackerReceivingData
                                          ? "OpenTrack connected (UDP active)"
                                          : "Waiting for OpenTrack on port " + bridge.trackerPort
                                    color: "#CCCCCC"; font.pixelSize: 11
                                }
                            }

                            // Driver
                            RowLayout {
                                spacing: 6
                                Text {
                                    text: bridge.driverInstalled ? "✓" : "○"
                                    color: bridge.driverInstalled ? "#4CAF50" : "#8E8E93"
                                    font.pixelSize: 13; font.weight: Font.Bold
                                }
                                Text {
                                    text: bridge.driverStatus
                                    color: "#CCCCCC"; font.pixelSize: 11
                                }
                            }

                            // DSP latency (only when running)
                            Text {
                                visible: bridge.pipelineRunning
                                text: "DSP latency: " + bridge.dspLatencyMs.toFixed(2) + " ms"
                                color: "#8E8E93"; font.pixelSize: 10
                            }
                        }
                    }

                    // Refresh devices button
                    Button {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        text: "🔄  Refresh devices"

                        background: Rectangle {
                            color:        parent.hovered ? "#3A3A3C" : "#2C2C2E"
                            radius:       8
                            border.color: "#3A3A3C"
                            border.width: 1
                        }

                        contentItem: Text {
                            text:  parent.text
                            color: "#7B1FA2"
                            font.pixelSize: 12
                            font.weight:    Font.Medium
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment:   Text.AlignVCenter
                        }

                        onClicked: bridge.refreshDevices()
                    }

                    // ── Sistema ───────────────────────────────────────────────
                    Text {
                        text: "Sistema"
                        color: "#8E8E93"
                        font.pixelSize: 12
                        font.weight: Font.Medium
                        topPadding: 4
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Text {
                            text: "Minimizar para bandeja"
                            color: "#CCCCCC"; font.pixelSize: 12
                            Layout.fillWidth: true
                        }
                        Switch {
                            id: minimizeToTraySwitch
                            checked: bridge.minimizeToTray
                            onToggled: bridge.setMinimizeToTray(checked)
                            indicator: Rectangle {
                                implicitWidth: 40; implicitHeight: 22
                                radius: 11; color: minimizeToTraySwitch.checked ? "#7B1FA2" : "#3A3A3C"
                                Rectangle {
                                    x: minimizeToTraySwitch.checked ? parent.width - width - 3 : 3
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 16; height: 16; radius: 8; color: "white"
                                    Behavior on x { NumberAnimation { duration: 100 } }
                                }
                            }
                            background: Item {}
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1
                            Text { text: "Iniciar com o Windows"; color: "#CCCCCC"; font.pixelSize: 12 }
                            Text { text: "Registra entrada em HKCU\\Run"; color: "#8E8E93"; font.pixelSize: 9 }
                        }
                        Switch {
                            id: startWithOSSwitch
                            checked: bridge.startWithOS
                            onToggled: bridge.setStartWithOS(checked)
                            indicator: Rectangle {
                                implicitWidth: 40; implicitHeight: 22
                                radius: 11; color: startWithOSSwitch.checked ? "#7B1FA2" : "#3A3A3C"
                                Rectangle {
                                    x: startWithOSSwitch.checked ? parent.width - width - 3 : 3
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 16; height: 16; radius: 8; color: "white"
                                    Behavior on x { NumberAnimation { duration: 100 } }
                                }
                            }
                            background: Item {}
                        }
                    }

                    // ── Hotkeys Globais ───────────────────────────────────────
                    Text {
                        text: "Hotkeys Globais"
                        color: "#8E8E93"
                        font.pixelSize: 12
                        font.weight: Font.Medium
                        topPadding: 4
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Text { text: "Ativar atalhos globais"; color: "#CCCCCC"; font.pixelSize: 12; Layout.fillWidth: true }
                        Switch {
                            id: hotkeysEnabledSwitch
                            checked: bridge.hotkeysEnabled
                            onToggled: bridge.setHotkeysEnabled(checked)
                            indicator: Rectangle {
                                implicitWidth: 40; implicitHeight: 22
                                radius: 11; color: hotkeysEnabledSwitch.checked ? "#7B1FA2" : "#3A3A3C"
                                Rectangle {
                                    x: hotkeysEnabledSwitch.checked ? parent.width - width - 3 : 3
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: 16; height: 16; radius: 8; color: "white"
                                    Behavior on x { NumberAnimation { duration: 100 } }
                                }
                            }
                            background: Item {}
                        }
                    }

                    Rectangle {
                        visible: bridge.hotkeysEnabled
                        Layout.fillWidth: true
                        color: "#1C1C1E"; radius: 8
                        border.color: "#3A3A3C"; border.width: 1
                        implicitHeight: hotkeysColumn.implicitHeight + 12

                        Column {
                            id: hotkeysColumn
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                            spacing: 4

                            Text { text: "Ctrl+F9  →  Toggle Processing"; color: "#CCCCCC"; font.pixelSize: 11; font.family: "monospace" }
                            Text { text: "Ctrl+F10 →  Toggle Tracking";   color: "#CCCCCC"; font.pixelSize: 11; font.family: "monospace" }
                            Text { text: "Ctrl+F11 →  Centralizar Áudio"; color: "#CCCCCC"; font.pixelSize: 11; font.family: "monospace" }
                        }
                    }

                } // ColumnLayout formLayout
            } // Flickable
        } // Rectangle body

        // ── Save button ─────────────────────────────────────────────────────
        Button {
            Layout.fillWidth: true
            Layout.preferredHeight: 42
            text: "Save"

            background: Rectangle {
                color:  parent.hovered ? "#9C27B0" : "#7B1FA2"
                radius: 10

                Behavior on color {
                    ColorAnimation { duration: 150 }
                }
            }

            contentItem: Text {
                text:  "Save"
                color: "white"
                font.pixelSize: 14
                font.weight:    Font.Medium
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment:   Text.AlignVCenter
            }

            onClicked: {
                bridge.saveConfig()
                root.close()
            }
        }
    }

    // HRTF file picker
    Platform.FileDialog {
        id: hrtfDialog
        title: "Select HRTF file"
        nameFilters: ["SOFA files (*.sofa)", "All files (*)"]
        onAccepted: {
            const path = file.toString().replace("file://", "")
            hrtfField.text = path
            bridge.setHrtfPath(path)
        }
    }
}

