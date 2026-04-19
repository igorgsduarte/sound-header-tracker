import QtQuick 2.15

// Design-time stub that mirrors the C++ AppBridge QObject.
// Used by DesignMain.qml so Qt Design Studio can render the UI without a C++ backend.
QtObject {
    id: root

    // ── Properties (mirror AppBridge Q_PROPERTYs) ────────────────────────────
    property bool   processingEnabled:        false
    property bool   configValid:              true
    property bool   canEnableProcessing:      true
    property bool   trackingEnabled:          true
    property bool   trackerReceivingData:     false
    property bool   pipelineRunning:          false

    property bool   exclusiveOutput:          true
    property bool   nearFieldEnabled:         true
    property real   headCircumferenceCm:      57.0
    property bool   itdEnabled:               true
    property bool   hrtfInterpolationEnabled: true

    property bool   hrtfUsingFallback:        true
    property bool   brtAvailable:             true
    property bool   brtActive:                false
    property bool   sofaLoaded:               false
    property string hrtfRuntimeError:         ""

    property int    outputDeviceIndex:        0
    property int    inputDeviceIndex:         0
    property var    availableDevices:         ["Headphones (USB Audio)", "HiFi Cable Output (VB-Audio)", "Speakers (Realtek HD)"]
    property double sampleRate:               48000
    property int    bufferSize:               64

    property string trackerHost:              "127.0.0.1"
    property int    trackerPort:              4242
    property real   trackerLossTimeoutMs:     500.0
    property real   trackerReturnToNeutralMs: 1500.0

    property string hrtfPath:                 ""
    property double smoothingFactor:          0.5

    property bool   minimizeToTray:           true
    property bool   startWithOS:              false
    property bool   hotkeysEnabled:           true
    property int    hotkeyToggleProcessing:   0x78
    property int    hotkeyToggleTracking:     0x79
    property int    hotkeyZeroTracker:        0x7A

    property string activeMode:               "music"
    property bool   driverInstalled:          true
    property string driverStatus:             "FlexASIO installed"
    property string audioBackend:             "wasapi"
    property bool   flexAsioInstalled:        true
    property string virtualDeviceStatus:      "ok"

    property string lastError:                ""
    property string appState:                 "dashboard"

    property double dspLatencyMs:             1.10
    property double dspLoadPercent:           35
    property int    dropoutCount:             0

    property real   trackYaw:                 0.0
    property real   trackPitch:               0.0
    property real   trackRoll:                0.0
    property real   trackX:                   0.0
    property real   trackY:                   0.0
    property real   trackZ:                   0.0
    property double trackerUpdateRateHz:      0
    property string trackerQuality:           "red"

    // ── Signals ───────────────────────────────────────────────────────────────
    signal radarUpdated(var sources, real yaw, real pitch, real headX, real headY, real headZ)

    // ── Methods (mirror AppBridge slots/invokables) ───────────────────────────
    function toggleProcessing() {
        if (!canEnableProcessing)
            return
        processingEnabled = !processingEnabled
        pipelineRunning = processingEnabled
        trackerReceivingData = processingEnabled && trackingEnabled
        trackerUpdateRateHz = trackerReceivingData ? 58.0 : 0.0
        trackerQuality = trackerReceivingData ? "green" : "red"
        brtActive = processingEnabled && activeMode === "game"
        if (!pipelineRunning) {
            sofaLoaded = false
            hrtfUsingFallback = true
        }
    }

    function toggleTracking() {
        trackingEnabled = !trackingEnabled
        trackerReceivingData = pipelineRunning && trackingEnabled
        trackerUpdateRateHz = trackerReceivingData ? 58.0 : 0.0
        trackerQuality = trackerReceivingData ? "green" : "red"
    }

    function saveConfig()                                {}
    function setOutputDevice(index)                      { outputDeviceIndex = index }
    function setInputDevice(index)                       { inputDeviceIndex = index }
    function setSampleRate(rate)                         { sampleRate = rate }
    function setBufferSize(size)                         { bufferSize = size }
    function setExclusiveOutput(v)                       { exclusiveOutput = v }
    function setNearFieldEnabled(v)                      { nearFieldEnabled = v }
    function setHeadCircumferenceCm(v)                   { headCircumferenceCm = v }
    function setItdEnabled(v)                            { itdEnabled = v }
    function setHrtfInterpolationEnabled(v)              { hrtfInterpolationEnabled = v }
    function setTrackerHost(host)                        { trackerHost = host }
    function setTrackerPort(port)                        { trackerPort = port }
    function setHrtfPath(path) {
        hrtfPath = path
        hrtfUsingFallback = (path === "")
        sofaLoaded = path !== "" && pipelineRunning && activeMode === "game"
        hrtfRuntimeError = ""
    }
    function setSmoothingFactor(v)                       { smoothingFactor = v }
    function setTrackerLossTimeoutMs(v)                  { trackerLossTimeoutMs = v }
    function setTrackerReturnToNeutralMs(v)              { trackerReturnToNeutralMs = v }
    function setMinimizeToTray(v)                        { minimizeToTray = v }
    function setStartWithOS(v)                           { startWithOS = v }
    function setHotkeysEnabled(v)                        { hotkeysEnabled = v }
    function setMode(mode) {
        activeMode = mode
        brtActive = processingEnabled && mode === "game"
    }
    function zeroTracker() {
        trackYaw = 0.0
        trackPitch = 0.0
        trackRoll = 0.0
        trackX = 0.0
        trackY = 0.0
        trackZ = 0.0
    }
    function refreshDevices()                            {}
    function activateFlexASIO()                          { audioBackend = "asio" }
    function dismissError()                              { lastError = "" }

    // Emit a demo radar frame every second so the canvas animates in design mode.
    property var _demoTimer: Timer {
        interval: 1000
        repeat:   true
        running:  true
        onTriggered: {
            const yaw = root.pipelineRunning ? (root.trackYaw + 7.5) % 360 : root.trackYaw
            const pitch = root.pipelineRunning ? Math.sin(Date.now() / 900.0) * 10.0 : root.trackPitch
            root.trackYaw = yaw
            root.trackPitch = pitch
            root.trackRoll = Math.cos(Date.now() / 1200.0) * 4.0
            root.trackX = Math.sin(Date.now() / 1400.0) * 6.0
            root.trackY = Math.cos(Date.now() / 1800.0) * 3.0
            root.trackZ = Math.sin(Date.now() / 1600.0) * 8.0

            const sources = [
                { azimuth: 45,  elevation:  10, intensity: 0.8 },
                { azimuth: -30, elevation: -5, intensity: 0.5 },
                { azimuth: 120, elevation:  0, intensity: 0.35 }
            ]
            root.radarUpdated(sources, root.trackYaw, root.trackPitch, root.trackX, root.trackY, root.trackZ)
        }
    }
}
