import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "components"

// Guided setup wizard — slides up over MainWindow on first launch or via "?" button.
// Walks the user through virtual audio, OpenTrack, HRTF, and simulator routing setup.
Item {
    id: root

    // Starts hidden below the parent; animates in when opened.
    y: parent ? parent.height : height
    visible: y < (parent ? parent.height : height)

    Behavior on y {
        NumberAnimation { duration: 280; easing.type: Easing.OutCubic }
    }

    property var bridge: appBridge

    property int currentStep: 0

    readonly property var steps: [
        {
            title: "Virtual Audio Device",
            icon:  "🔊",
            body:  "SHT intercepts 7.1 surround audio via a virtual cable. "
                 + "The standard VB-Cable only has 2 channels — you need a version with 8 channels.\n\n"
                 + "Option A — VB-Audio Hi-Fi Cable (recommended, free):\n"
                 + "1. Download and install \"VB-Audio Hi-Fi Cable & ASIO Bridge\"\n"
                 + "2. Restart the PC when prompted\n"
                 + "3. It will appear as \"HiFi Cable Output\" (8-ch input) in Windows Sound\n\n"
                 + "Option B — Voicemeeter Banana (free, more flexible):\n"
                 + "1. Download and install Voicemeeter Banana\n"
                 + "2. Restart the PC — it creates virtual VAIO devices\n"
                 + "3. Use \"Voicemeeter Output\" as the input device in SHT\n\n"
                 + "After install: open SHT Settings (⚙) and select the virtual device as Input.",
            link:  "https://vb-audio.com/Cable/index.htm",
            linkLabel: "Download VB-Audio Hi-Fi Cable"
        },
        {
            title: "Configure OpenTrack",
            icon:  "🎯",
            body:  "OpenTrack sends head rotation via UDP binary packets. "
                 + "SHT listens on port 4242 by default.\n\n"
                 + "In OpenTrack:\n"
                 + "1. Under Output, select \"UDP over network\" (NOT FreeTrack, NOT Virtual Joystick)\n"
                 + "2. Click the wrench icon next to Output → set:\n"
                 + "   • Destination host: 127.0.0.1\n"
                 + "   • Port: 4242\n"
                 + "3. Confirm your tracker source is working (green dot in OpenTrack)\n"
                 + "4. Click Start in OpenTrack\n"
                 + "5. Start SHT audio processing (⏻ button)\n\n"
                 + "The tracking dot in SHT turns green when orientation data arrives.",
            link:  "https://github.com/opentrack/opentrack/releases",
            linkLabel: "Download OpenTrack"
        },
        {
            title: "Route Simulator Audio",
            icon:  "🎮",
            body:  "Set your game or simulator to output audio through the virtual cable "
                 + "instead of directly to your headphones.\n\n"
                 + "iRacing:\n"
                 + "1. In iRacing Options → Sound, set \"Sound Device\" to the virtual cable input "
                 + "(e.g. \"HiFi Cable Input\" or \"Voicemeeter Input\")\n"
                 + "2. If the virtual cable doesn't appear, restart iRacing after installing it\n"
                 + "3. Enable \"Surround Sound\" in iRacing audio settings if available\n\n"
                 + "Other sims (DCS, MSFS, AC, rFactor 2 etc.):\n"
                 + "Open the sim's audio/sound settings and set output to the virtual cable input.\n\n"
                 + "System-wide (all Windows audio):\n"
                 + "Right-click speaker → Sound settings → Output → select virtual cable input.\n"
                 + "Note: this routes ALL system sounds through SHT.\n\n"
                 + "SHT binaural output goes to your real headphones — set that in SHT Settings (⚙)."
        },
        {
            title: "HRTF Configuration",
            icon:  "🎧",
            body:  "HRTF files give SHT a personalised ear model for accurate 3D sound. "
                 + "A built-in synthetic HRTF works out of the box.\n\n"
                 + "To use a personalised HRTF (better quality):\n"
                 + "1. Download a free SOFA file from sofacoustics.org\n"
                 + "   (look for \"KEMAR\" or \"LISTEN\" databases for good free options)\n"
                 + "2. Open SHT Settings (⚙ gear icon)\n"
                 + "3. Click Browse next to \"HRTF file\" and select your .sofa file\n"
                 + "4. Click Save — the yellow \"Using synthetic fallback\" warning disappears\n\n"
                 + "Without a file, SHT uses a high-quality synthetic HRTF automatically. "
                 + "Personalised HRTFs usually sound significantly better.",
            link:  "https://sofacoustics.org/data/database/",
            linkLabel: "Browse free SOFA databases"
        },
        {
            title: "You're Ready!",
            icon:  "✅",
            body:  "Setup complete. Quick-start checklist:\n\n"
                 + "☐ VB-Audio Hi-Fi Cable (or Voicemeeter) installed — 8-ch device visible in Windows Sound\n"
                 + "☐ SHT Settings (⚙): Input = virtual cable, Output = your headphones\n"
                 + "☐ OpenTrack running, Output = \"UDP over network\" → 127.0.0.1:4242, started\n"
                 + "☐ Game/sim audio output = virtual cable input\n\n"
                 + "Then in SHT:\n"
                 + "1. Press ⏻ to start audio processing (turns purple when active)\n"
                 + "2. Press ⊕ to enable head tracking (dot turns green when receiving data)\n"
                 + "3. Move your head — the radar should respond in real-time",
        }
    ]

    function open()  { root.y = 0; currentStep = 0 }
    function close() { root.y = parent ? parent.height : height }

    // ── Background ──────────────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        color:        "#111111"
        radius:       15
        border.color: "#2C2C2E"
        border.width: 1
    }

    // ── Content ─────────────────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill:    parent
        anchors.margins: 16
        spacing:         10

        // ── Header ──────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Back / previous step (or close on step 0)
            IconButton {
                implicitWidth:  36
                implicitHeight: 36
                iconText:       currentStep === 0 ? "×" : "←"
                onClicked: {
                    if (currentStep > 0) {
                        currentStep--
                    } else {
                        root.close()
                    }
                }
                ToolTip.visible: hovered
                ToolTip.text:    currentStep === 0 ? "Close" : "Previous step"
                ToolTip.delay:   400
            }

            Text {
                Layout.fillWidth: true
                text:             "Setup Guide"
                color:            "white"
                font.pixelSize:   15
                font.weight:      Font.Medium
                horizontalAlignment: Text.AlignHCenter
            }

            // Step counter
            Text {
                text:  (currentStep + 1) + " / " + steps.length
                color: "#8E8E93"
                font.pixelSize: 12
            }
        }

        // ── Progress dots ────────────────────────────────────────────────────
        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: 6

            Repeater {
                model: steps.length
                delegate: Rectangle {
                    width:  index === currentStep ? 20 : 6
                    height: 6
                    radius: 3
                    color:  index <= currentStep ? "#7B1FA2" : "#3A3A3C"

                    Behavior on width { NumberAnimation { duration: 200 } }
                    Behavior on color { ColorAnimation { duration: 200 } }
                }
            }
        }

        // ── Step content ─────────────────────────────────────────────────────
        Rectangle {
            Layout.fillWidth:  true
            Layout.fillHeight: true
            color:             "#1C1C1E"
            radius:            10

            Flickable {
                anchors.fill:    parent
                anchors.margins: 16
                contentHeight:   stepContent.implicitHeight
                clip:            true

                ColumnLayout {
                    id: stepContent
                    width: parent.width
                    spacing: 12

                    // Step icon
                    Text {
                        Layout.alignment: Qt.AlignHCenter
                        text:             steps[currentStep].icon || ""
                        font.pixelSize:   36
                    }

                    // Step title
                    Text {
                        Layout.fillWidth: true
                        text:             steps[currentStep].title
                        color:            "white"
                        font.pixelSize:   16
                        font.weight:      Font.Medium
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode:         Text.WordWrap
                    }

                    // Step body
                    Text {
                        Layout.fillWidth: true
                        text:             steps[currentStep].body
                        color:            "#CCCCCC"
                        font.pixelSize:   13
                        lineHeight:       1.4
                        wrapMode:         Text.WordWrap
                    }

                    // Optional link button
                    Button {
                        visible:          !!steps[currentStep].link
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        text:             steps[currentStep].linkLabel || "Open link"
                        onClicked:        Qt.openUrlExternally(steps[currentStep].link)

                        background: Rectangle {
                            color:        parent.hovered ? "#3A3A3C" : "#2C2C2E"
                            radius:       8
                            border.color: "#3A3A3C"
                            border.width: 1
                        }

                        contentItem: Text {
                            text:  parent.text
                            color: "#7B1FA2"
                            font.pixelSize: 13
                            font.weight:    Font.Medium
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment:   Text.AlignVCenter
                        }
                    }

                    // "Rescan" button shown only on the Virtual Audio Device step (step 0)
                    Button {
                        visible:          currentStep === 0
                        Layout.fillWidth: true
                        text: bridge.virtualDeviceStatus === "ok"
                              ? "✓  Virtual cable detectado!"
                              : "🔄  Já instalei — Escanear novamente"

                        background: Rectangle {
                            color: {
                                if (bridge.virtualDeviceStatus === "ok") return "#1B3A1B"
                                return parent.hovered ? "#2A1A2E" : "#1C1C1E"
                            }
                            radius:       8
                            border.color: bridge.virtualDeviceStatus === "ok" ? "#4CAF50" : "#7B1FA2"
                            border.width: 1
                        }

                        contentItem: Text {
                            text:  parent.text
                            color: bridge.virtualDeviceStatus === "ok" ? "#4CAF50" : "#7B1FA2"
                            font.pixelSize: 12
                            font.weight:    Font.Medium
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment:   Text.AlignVCenter
                        }

                        onClicked: {
                            if (bridge.virtualDeviceStatus !== "ok") {
                                bridge.refreshDevices()
                            }
                        }
                    }
                }
            }
        }

        // ── Navigation buttons ────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Skip / close (only before last step)
            Button {
                visible:              currentStep < steps.length - 1
                Layout.preferredWidth: 80
                Layout.preferredHeight: 42
                text: "Skip"
                onClicked: root.close()

                background: Rectangle {
                    color:  parent.hovered ? "#3A3A3C" : "#2C2C2E"
                    radius: 10
                }

                contentItem: Text {
                    text:  "Skip"
                    color: "#8E8E93"
                    font.pixelSize: 13
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment:   Text.AlignVCenter
                }
            }

            Item { Layout.fillWidth: true }

            // Next / Done
            Button {
                Layout.preferredHeight: 42
                Layout.preferredWidth:  currentStep < steps.length - 1 ? 120 : 140
                text: currentStep < steps.length - 1 ? "Next →" : "Start using SHT"

                onClicked: {
                    if (currentStep < steps.length - 1) {
                        currentStep++
                    } else {
                        root.close()
                    }
                }

                background: Rectangle {
                    color:  parent.hovered ? "#9C27B0" : "#7B1FA2"
                    radius: 10

                    Behavior on color { ColorAnimation { duration: 150 } }
                }

                contentItem: Text {
                    text:  parent.text
                    color: "white"
                    font.pixelSize: 13
                    font.weight:    Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment:   Text.AlignVCenter
                }
            }
        }
    }
}
