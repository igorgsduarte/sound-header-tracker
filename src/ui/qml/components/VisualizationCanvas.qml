import QtQuick 2.15

// 2-D spatial radar canvas showing head orientation and sound source positions.
// Driven by the radarUpdated(sources, yaw, pitch) signal from appBridge.
Canvas {
    id: root

    implicitWidth:  300
    implicitHeight: 300

    // Updated by AppBridge.radarUpdated signal
    property var   radarSources: []
    property real  headYaw:      0.0
    property real  headPitch:    0.0

    // In production: appBridge context property from C++.
    // In design mode: set by MainWindow which receives it from DesignMain.qml.
    property var bridge: appBridge

    // Connect to the bridge signal when the component is ready
    Component.onCompleted: {
        if (bridge) bridge.radarUpdated.connect(onRadarUpdate)
    }

    Component.onDestruction: {
        if (bridge) bridge.radarUpdated.disconnect(onRadarUpdate)
    }

    function onRadarUpdate(sources, yaw, pitch) {
        root.radarSources = sources
        root.headYaw      = yaw
        root.headPitch    = pitch
        root.requestPaint()
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()

        const cx = width  / 2
        const cy = height / 2
        const r  = Math.min(width, height) / 2 - 10

        // Background
        ctx.fillStyle = "#000000"
        ctx.fillRect(0, 0, width, height)

        // Concentric reference rings
        ctx.strokeStyle = "#1E1E1E"
        ctx.lineWidth   = 1
        for (let i = 1; i <= 3; i++) {
            ctx.beginPath()
            ctx.arc(cx, cy, r * i / 3, 0, 2 * Math.PI)
            ctx.stroke()
        }

        // Cross-hairs
        ctx.strokeStyle = "#1E1E1E"
        ctx.beginPath(); ctx.moveTo(cx, cy - r); ctx.lineTo(cx, cy + r); ctx.stroke()
        ctx.beginPath(); ctx.moveTo(cx - r, cy); ctx.lineTo(cx + r, cy); ctx.stroke()

        // ── 7.1 Speaker icons ─────────────────────────────────────────────────
        // Positions: azimuth in degrees (0=front/top, positive=right)
        const speakers = [
            { az:   0, label: "C"  },
            { az: -30, label: "FL" },
            { az:  30, label: "FR" },
            { az: -90, label: "SL" },
            { az:  90, label: "SR" },
            { az: -150, label: "RL" },
            { az:  150, label: "RR" },
        ]
        const spDist = r * 0.86
        const spSize = Math.max(10, r * 0.115)

        function drawSpeaker(sx, sy, sz) {
            // Cabinet outer ring
            ctx.beginPath()
            ctx.arc(sx, sy, sz, 0, 2 * Math.PI)
            ctx.fillStyle = "#141414"
            ctx.fill()
            ctx.strokeStyle = "#3A3A3C"
            ctx.lineWidth = 1
            ctx.stroke()

            // Speaker cone rings
            for (let ring = 1; ring <= 3; ring++) {
                ctx.beginPath()
                ctx.arc(sx, sy, sz * (0.75 - ring * 0.18), 0, 2 * Math.PI)
                ctx.strokeStyle = "#2C2C2E"
                ctx.lineWidth = 0.8
                ctx.stroke()
            }

            // Dust cap centre
            ctx.beginPath()
            ctx.arc(sx, sy, sz * 0.18, 0, 2 * Math.PI)
            ctx.fillStyle = "#2C2C2E"
            ctx.fill()
        }

        for (let sp of speakers) {
            const azRad = sp.az * Math.PI / 180
            const sx = cx + spDist * Math.sin(azRad)
            const sy = cy - spDist * Math.cos(azRad)
            drawSpeaker(sx, sy, spSize)
        }

        // Head icon (filled ellipse at centre, drawn via scale trick)
        ctx.fillStyle = "#7B1FA2"
        ctx.save()
        ctx.beginPath()
        ctx.translate(cx, cy)
        ctx.scale(10 / 14, 1)
        ctx.arc(0, 0, 14, 0, 2 * Math.PI)
        ctx.restore()
        ctx.fill()

        // Sound sources
        for (let s = 0; s < radarSources.length; s++) {
            const src = radarSources[s]
            const az  = (src.azimuth  || 0) * Math.PI / 180
            const el  = (src.elevation || 0) * Math.PI / 180

            // Project azimuth/elevation onto 2D plane
            const dist = Math.cos(el) * r * Math.min(src.intensity || 0.5, 1.0)
            const sx   = cx + dist * Math.sin(az)
            const sy   = cy - dist * Math.cos(az)

            const srcR = 5 + (src.intensity || 0.5) * 5

            ctx.fillStyle = "rgba(255, 255, 255, 0.8)"
            ctx.beginPath()
            ctx.arc(sx, sy, srcR, 0, 2 * Math.PI)
            ctx.fill()
        }
    }
}
