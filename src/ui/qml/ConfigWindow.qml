import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Qt.labs.platform 1.1 as Platform
import "components"

// Settings / configuration panel — modal popup over MainWindow.
Popup {
    id: root

    width:          360
    height:         500
    modal:          true
    focus:          true
    closePolicy:    Popup.CloseOnEscape

    // Centre relative to parent window
    x: Math.round((parent.width  - width)  / 2)
    y: Math.round((parent.height - height) / 2)

    background: Rectangle {
        color:        "#111111"
        radius:       15
        border.color: "#2C2C2E"
        border.width: 1
    }

    // ── Header ─────────────────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill:    parent
        anchors.margins: 16
        spacing:         12

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            IconButton {
                implicitWidth:  36
                implicitHeight: 36
                isActive:       appBridge.processingEnabled
                activeColor:    "#7B1FA2"
                inactiveColor:  "#1C1C1E"
                iconText:       "⏻"
                onClicked:      appBridge.toggleProcessing()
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

                    // Output device
                    Text { text: "Output device"; color: "#8E8E93"; font.pixelSize: 12 }
                    CustomComboBox {
                        id: deviceCombo
                        Layout.fillWidth: true
                        model: appBridge.availableDevices
                        currentIndex: appBridge.outputDeviceIndex >= 0
                                      ? appBridge.outputDeviceIndex : 0
                        onCurrentIndexChanged: appBridge.setOutputDevice(currentIndex)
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
                                    const v = String(Math.round(appBridge.sampleRate))
                                    const idx = model.indexOf(v)
                                    return idx >= 0 ? idx : 1
                                }
                                onCurrentIndexChanged: appBridge.setSampleRate(
                                    parseFloat(model[currentIndex]))
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            Text { text: "Buffer size"; color: "#8E8E93"; font.pixelSize: 12 }
                            CustomComboBox {
                                id: bufferCombo
                                Layout.fillWidth: true
                                model: ["64", "128", "256", "512", "1024"]
                                currentIndex: {
                                    const v = String(appBridge.bufferSize)
                                    const idx = model.indexOf(v)
                                    return idx >= 0 ? idx : 0
                                }
                                onCurrentIndexChanged: appBridge.setBufferSize(
                                    parseInt(model[currentIndex]))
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
                                text: appBridge.trackerHost
                                placeholderText: "127.0.0.1"
                                onEditingFinished: appBridge.setTrackerHost(text)
                            }
                        }

                        ColumnLayout {
                            width: 80
                            Text { text: "Port"; color: "#8E8E93"; font.pixelSize: 12 }
                            CustomTextField {
                                id: portField
                                width: 80
                                text: String(appBridge.trackerPort)
                                placeholderText: "4242"
                                inputMethodHints: Qt.ImhDigitsOnly
                                onEditingFinished: appBridge.setTrackerPort(parseInt(text) || 4242)
                            }
                        }
                    }

                    // HRTF file
                    Text { text: "HRTF file"; color: "#8E8E93"; font.pixelSize: 12 }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        CustomTextField {
                            id: hrtfField
                            Layout.fillWidth: true
                            text: appBridge.hrtfPath
                            placeholderText: "Path to .sofa file…"
                            onEditingFinished: appBridge.setHrtfPath(text)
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

                    // Smoothing factor
                    Text { text: "Smoothing factor"; color: "#8E8E93"; font.pixelSize: 12 }
                    CustomSlider {
                        id: smoothSlider
                        Layout.fillWidth: true
                        value: appBridge.smoothingFactor
                        onMoved: appBridge.setSmoothingFactor(value)
                    }
                }
            }
        }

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
                appBridge.saveConfig()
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
            appBridge.setHrtfPath(path)
        }
    }
}
