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
                contentWidth:       width
                contentHeight:      formLayout.implicitHeight
                boundsBehavior:     Flickable.StopAtBounds
                clip:               true
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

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

                    // ── Backend de Áudio ──────────────────────────────────────
                    Rectangle {
                        Layout.fillWidth: true
                        color: "#2C2C2E"
                        radius: 8
                        implicitHeight: backendCol.implicitHeight + 16

                        ColumnLayout {
                            id: backendCol
                            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "Backend de Áudio"
                                    color: "#8E8E93"; font.pixelSize: 12; font.weight: Font.Medium
                                    Layout.fillWidth: true
                                }
                                Text {
                                    text: bridge.audioBackend === "asio"
                                          ? "🟢 ASIO (FlexASIO)"
                                          : "🟡 WASAPI"
                                    color: bridge.audioBackend === "asio" ? "#4CAF50" : "#FFC107"
                                    font.pixelSize: 12; font.weight: Font.Medium
                                }
                            }

                            // "Usar FlexASIO" — FlexASIO installed but WASAPI currently active
                            Button {
                                visible: bridge.flexAsioInstalled && bridge.audioBackend !== "asio"
                                Layout.fillWidth: true
                                implicitHeight: 32
                                text: "⚡  Usar FlexASIO (Recomendado)"

                                background: Rectangle {
                                    color:        parent.hovered ? "#5E35B1" : "#4A148C"
                                    radius:       6
                                    border.color: "#7B1FA2"
                                    border.width: 1
                                }
                                contentItem: Text {
                                    text: parent.text; color: "white"
                                    font.pixelSize: 12; font.weight: Font.Medium
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment:   Text.AlignVCenter
                                }
                                onClicked: bridge.activateFlexASIO()

                                ToolTip.visible: hovered
                                ToolTip.delay:   600
                                ToolTip.text:    "Ativa o FlexASIO como backend de áudio.\n" +
                                                 "Captura por loopback WASAPI sem driver virtual — sem eco."
                            }

                            // "Baixar FlexASIO" — not installed yet
                            Button {
                                visible: !bridge.flexAsioInstalled
                                Layout.fillWidth: true
                                implicitHeight: 32
                                text: "⬇  Baixar FlexASIO"

                                background: Rectangle {
                                    color:        parent.hovered ? "#37474F" : "#263238"
                                    radius:       6
                                    border.color: "#455A64"
                                    border.width: 1
                                }
                                contentItem: Text {
                                    text: parent.text; color: "#90A4AE"
                                    font.pixelSize: 12; font.weight: Font.Medium
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment:   Text.AlignVCenter
                                }
                                onClicked: Qt.openUrlExternally(
                                    "https://github.com/dechamps/FlexASIO/releases")

                                ToolTip.visible: hovered
                                ToolTip.delay:   600
                                ToolTip.text:    "Abre o GitHub do FlexASIO para download e instalação.\n" +
                                                 "Após instalar, clique em Refresh e reinicie o SHT."
                            }

                            Text {
                                visible: bridge.audioBackend !== "asio"
                                text: "FlexASIO elimina o eco: usa loopback sem precisar de driver virtual."
                                color: "#8E8E93"; font.pixelSize: 10
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }
                    }

                    // WASAPI Exclusive Mode toggle (only relevant in WASAPI mode)
                    RowLayout {
                        visible: bridge.audioBackend !== "asio"
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            Layout.fillWidth: true
                            text: "WASAPI Exclusive Mode"
                            color: exclusiveOutputSwitch.checked ? "#A78BFA" : "#8E8E93"
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                            HoverHandler { id: exclusiveHover }
                            ToolTip.visible: exclusiveHover.hovered
                            ToolTip.delay:   600
                            ToolTip.text:    "Removes output from Windows mixer — prevents feedback loop.\n" +
                                             "Requires headphones as a dedicated output device.\n" +
                                             "Falls back to shared mode if the hardware rejects exclusive access."
                        }

                        Switch {
                            id: exclusiveOutputSwitch
                            checked: bridge.exclusiveOutput
                            onToggled: bridge.setExclusiveOutput(checked)
                        }
                    }

                    // Near-Field Attenuation toggle (BRT binaural)
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            Layout.fillWidth: true
                            text: "Near-Field Attenuation"
                            color: nearFieldSwitch.checked ? "#A78BFA" : "#8E8E93"
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                            HoverHandler { id: nearFieldHover }
                            ToolTip.visible: nearFieldHover.hovered
                            ToolTip.delay:   600
                            ToolTip.text:    "Enables distance-based ILD compensation for sources at ~0.70 m.\n" +
                                             "Applies only when BRT binaural engine is active (Games mode).\n" +
                                             "Requires pipeline restart to take effect."
                        }

                        Switch {
                            id: nearFieldSwitch
                            checked: bridge.nearFieldEnabled
                            onToggled: bridge.setNearFieldEnabled(checked)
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

                            HoverHandler { id: headCircumHover }
                            ToolTip.visible: headCircumHover.hovered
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

                            textFromValue: function(val) { return val + " cm" }
                            valueFromText: function(txt) { return parseInt(txt) }
                        }
                    }

                    // ITD Simulation toggle (BRT binaural)
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            Layout.fillWidth: true
                            text: "ITD Simulation"
                            color: itdSwitch.checked ? "#A78BFA" : "#8E8E93"
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                            HoverHandler { id: itdHover }
                            ToolTip.visible: itdHover.hovered
                            ToolTip.delay:   600
                            ToolTip.text:    "Enables Interaural Time Difference (ITD) simulation.\n" +
                                             "When on, BRT applies the Woodworth spherical-head ITD model.\n" +
                                             "Disable to reduce CPU at the cost of localisation accuracy.\n" +
                                             "Applies only in BRT Games mode. Requires pipeline restart."
                        }

                        Switch {
                            id: itdSwitch
                            checked: bridge.itdEnabled
                            onToggled: bridge.setItdEnabled(checked)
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
                                        ? "Alta Qualidade: ativa apenas a interpolação entre medições HRTF.\nO renderizador continua em UPOLS (não alterna para IIR).\nAplica no modo Game/BRT e requer reinício do pipeline."
                                        : "Alta Performance: desativa apenas a interpolação entre medições HRTF.\nO método de convolução permanece UPOLS (sem modo IIR).\nAplica no modo Game/BRT e requer reinício do pipeline."

                                    property bool containsMouse: false
                                    HoverHandler { onHoveredChanged: parent.containsMouse = hovered }
                                }
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: "Absorção de ar: ainda não implementada nesta versão."
                        color: "#8E8E93"
                        font.pixelSize: 10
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

                        Text { text: "HRTF / SOFA file"; color: "#8E8E93"; font.pixelSize: 12 }

                        Item { Layout.fillWidth: true }

                        Text {
                            text: {
                                if (!bridge.pipelineRunning) return "Runtime: aguardando processamento"
                                if (bridge.activeMode !== "game") return "Runtime: modo Music (legado)"
                                if (bridge.hrtfRuntimeError !== "") return "Runtime: erro (fallback ativo)"
                                if (bridge.sofaLoaded) return "Runtime: SOFA carregado"
                                if (bridge.hrtfUsingFallback) return "Runtime: fallback sintético"
                                return "Runtime: inicializando"
                            }
                            color: {
                                if (!bridge.pipelineRunning || bridge.activeMode !== "game") return "#8E8E93"
                                if (bridge.hrtfRuntimeError !== "") return "#FF5252"
                                if (bridge.sofaLoaded) return "#4CAF50"
                                if (bridge.hrtfUsingFallback) return "#FFC107"
                                return "#8E8E93"
                            }
                            Layout.preferredWidth: 170
                            Layout.maximumWidth: 190
                            horizontalAlignment: Text.AlignRight
                            elide: Text.ElideRight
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

                    Text {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: {
                            if (bridge.activeMode !== "game")
                                return "Runtime SOFA/BRT é aplicado apenas no modo Game."
                            if (!bridge.pipelineRunning)
                                return "Inicie o processamento para validar o arquivo SOFA em runtime."
                            if (bridge.hrtfRuntimeError !== "")
                                return "Falha de runtime: " + bridge.hrtfRuntimeError + " — fallback sintético ativo."
                            if (bridge.sofaLoaded)
                                return "SOFA carregado em runtime (BRT ativo)."
                            if (bridge.hrtfUsingFallback)
                                return "SOFA indisponível em runtime. Usando fallback sintético."
                            return "Aguardando status do runtime."
                        }
                        color: {
                            if (bridge.hrtfRuntimeError !== "") return "#FF8A80"
                            if (bridge.sofaLoaded) return "#81C784"
                            if (bridge.hrtfUsingFallback) return "#FFD54F"
                            return "#8E8E93"
                        }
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
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "Timeout perda (ms)"; color: "#8E8E93"; font.pixelSize: 10 }
                            SpinBox {
                                id: lossTimeoutSpinBox
                                Layout.fillWidth: true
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
                            Layout.fillWidth: true
                            spacing: 2
                            Text { text: "Duração retorno (ms)"; color: "#8E8E93"; font.pixelSize: 10 }
                            SpinBox {
                                id: returnToNeutralSpinBox
                                Layout.fillWidth: true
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
                                    Layout.fillWidth: true
                                    text: {
                                        if (bridge.virtualDeviceStatus === "ok")
                                            return "Virtual audio cable detected"
                                        if (bridge.virtualDeviceStatus === "insufficient-channels")
                                            return "Virtual cable has insufficient channels (< 8ch)"
                                        return "Virtual audio cable not found"
                                    }
                                    wrapMode: Text.WordWrap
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
                                    Layout.fillWidth: true
                                    text: bridge.pipelineRunning
                                          ? "Audio pipeline running"
                                          : "Pipeline stopped (press ⏻ to start)"
                                    wrapMode: Text.WordWrap
                                    color: "#CCCCCC"; font.pixelSize: 11
                                }
                            }

                            // Tracker
                            RowLayout {
                                spacing: 6
                                Text {
                                    text: bridge.trackerQuality === "green" ? "✓"
                                          : (bridge.trackerQuality === "yellow" ? "◐" : "✗")
                                    color: bridge.trackerQuality === "green" ? "#4CAF50"
                                           : (bridge.trackerQuality === "yellow" ? "#FFC107" : "#FF5252")
                                    font.pixelSize: 13; font.weight: Font.Bold
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: {
                                        if (!bridge.pipelineRunning) return "Pipeline parado (inicie para medir taxa UDP)"
                                        if (!bridge.trackingEnabled) return "Head tracking desativado"
                                        if (bridge.trackerQuality === "green")
                                            return "OpenTrack estável (" + bridge.trackerUpdateRateHz.toFixed(1) + " Hz)"
                                        if (bridge.trackerQuality === "yellow")
                                            return "OpenTrack com taxa reduzida (" + bridge.trackerUpdateRateHz.toFixed(1) + " Hz)"
                                        return "OpenTrack sem dados suficientes (" + bridge.trackerUpdateRateHz.toFixed(1) + " Hz)"
                                    }
                                    wrapMode: Text.WordWrap
                                    color: "#CCCCCC"; font.pixelSize: 11
                                }
                            }

                            // FlexASIO / backend
                            RowLayout {
                                spacing: 6
                                Text {
                                    text: bridge.audioBackend === "asio" ? "✓" : (bridge.flexAsioInstalled ? "○" : "✗")
                                    color: bridge.audioBackend === "asio" ? "#4CAF50" : (bridge.flexAsioInstalled ? "#FFC107" : "#FF5252")
                                    font.pixelSize: 13; font.weight: Font.Bold
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: bridge.audioBackend === "asio"
                                          ? "FlexASIO ativo (ASIO)"
                                          : (bridge.flexAsioInstalled
                                             ? "FlexASIO instalado — clique em ⚡ para ativar"
                                             : "FlexASIO não instalado — WASAPI em uso")
                                    wrapMode: Text.WordWrap
                                    color: "#CCCCCC"; font.pixelSize: 11
                                }
                            }

                            // DSP latency (only when running)
                            Text {
                                visible: bridge.pipelineRunning
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: "DSP latency: " + bridge.dspLatencyMs.toFixed(2) + " ms"
                                    + "  |  Carga: " + bridge.dspLoadPercent.toFixed(0) + "%"
                                color: bridge.dspLoadPercent > 100 ? "#FF5252"
                                       : (bridge.dspLoadPercent > 80 ? "#FFC107" : "#8E8E93")
                                font.pixelSize: 10
                            }
                            Text {
                                visible: bridge.pipelineRunning && bridge.dspLoadPercent > 80
                                text: "⚠ Carga DSP acima de 80% do buffer."
                                color: bridge.dspLoadPercent > 100 ? "#FF5252" : "#FFC107"
                                font.pixelSize: 10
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

