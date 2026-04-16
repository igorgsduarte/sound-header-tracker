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

    // Connect to the bridge signal when the component is ready
    Component.onCompleted: {
        appBridge.radarUpdated.connect(onRadarUpdate)
    }

    Component.onDestruction: {
        appBridge.radarUpdated.disconnect(onRadarUpdate)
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
