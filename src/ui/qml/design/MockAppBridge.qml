import QtQuick 2.15

// Design-time stub that mirrors the C++ AppBridge QObject.
// Used by DesignMain.qml so Qt Design Studio can render the UI without a C++ backend.
QtObject {
    id: root

    // ── Properties (mirror AppBridge Q_PROPERTYs) ────────────────────────────
    property bool   processingEnabled:    false
    property bool   configValid:          true
    property bool   canEnableProcessing:  true
    property bool   trackingEnabled:      true
    property bool   trackerReceivingData: false
    property bool   pipelineRunning:      false
    property bool   hrtfUsingFallback:    true
    property int    outputDeviceIndex:    0
    property int    inputDeviceIndex:     0
    property var    availableDevices:     ["Headphones (USB Audio)", "HiFi Cable Output (VB-Audio)", "Speakers (Realtek HD)"]
    property double sampleRate:           48000
    property int    bufferSize:           64
    property string trackerHost:          "127.0.0.1"
    property int    trackerPort:          4242
    property string hrtfPath:            ""
    property double smoothingFactor:      0.5
    property string activeMode:           "music"

    // ── Signals ───────────────────────────────────────────────────────────────
    signal radarUpdated(var sources, real yaw, real pitch, real headX, real headY, real headZ)

    // ── Methods (mirror AppBridge slots/invokables) ───────────────────────────
    function toggleProcessing() {
        if (canEnableProcessing) {
            processingEnabled    = !processingEnabled
            pipelineRunning      = processingEnabled
            trackerReceivingData = processingEnabled
        }
    }
    function toggleTracking()            { trackingEnabled    = !trackingEnabled }
    function saveConfig()                {}
    function setOutputDevice(index)      { outputDeviceIndex  = index  }
    function setInputDevice(index)       { inputDeviceIndex   = index  }
    function setSampleRate(rate)         { sampleRate         = rate   }
    function setBufferSize(size)         { bufferSize         = size   }
    function setTrackerHost(host)        { trackerHost        = host   }
    function setTrackerPort(port)        { trackerPort        = port   }
    function setHrtfPath(path)           { hrtfPath           = path; hrtfUsingFallback = (path === "") }
    function setSmoothingFactor(v)       { smoothingFactor    = v      }
    function setMode(mode)               { activeMode         = mode   }

    // Emit a demo radar frame every second so the canvas animates in design mode.
    property var _demoTimer: Timer {
        interval: 1000
        repeat:   true
        running:  true
        onTriggered: {
            const sources = [
                { azimuth: 45,  elevation:  10, intensity: 0.8 },
                { azimuth: -30, elevation: -5,  intensity: 0.5 }
            ]
            root.radarUpdated(sources, 15.0, 5.0, -8.0, 3.5, 12.0)
        }
    }
}
