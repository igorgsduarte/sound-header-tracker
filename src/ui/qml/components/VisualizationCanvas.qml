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
    property real  headX:        0.0
    property real  headY:        0.0
    property real  headZ:        0.0

    // In production: appBridge context property from C++.
    // In design mode: set by MainWindow which receives it from DesignMain.qml.
    property var bridge: appBridge

    Component.onCompleted: {
        if (bridge) bridge.radarUpdated.connect(onRadarUpdate)
    }

    Component.onDestruction: {
        if (bridge) bridge.radarUpdated.disconnect(onRadarUpdate)
    }

    function onRadarUpdate(sources, yaw, pitch, hx, hy, hz) {
        root.radarSources = sources
        root.headYaw      = yaw
        root.headPitch    = pitch
        root.headX        = hx
        root.headY        = hy
        root.headZ        = hz
        root.requestPaint()
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()

        const cx = width / 2
        const cy = height / 2
        const r  = Math.min(width, height) * 0.43

        ctx.fillStyle = "#000000"
        ctx.fillRect(0, 0, width, height)

        for (let i = 1; i <= 3; i++) {
            const rr = r * i / 3
            ctx.beginPath()
            ctx.arc(cx, cy, rr, 0, 2 * Math.PI)
            ctx.strokeStyle = i === 3 ? "#2B2B2D" : "#1D1D1F"
            ctx.lineWidth = 1
            ctx.stroke()
        }

        ctx.strokeStyle = "#1D1D1F"
        ctx.lineWidth = 1
        ctx.beginPath(); ctx.moveTo(cx, cy - r); ctx.lineTo(cx, cy + r); ctx.stroke()
        ctx.beginPath(); ctx.moveTo(cx - r, cy); ctx.lineTo(cx + r, cy); ctx.stroke()

        for (let s = 0; s < radarSources.length; s++) {
            const src = radarSources[s]
            const az = (src.azimuth || 0) * Math.PI / 180
            const el = (src.elevation || 0) * Math.PI / 180
            const intensity = Math.max(0.05, Math.min(1.0, src.intensity || 0.5))

            const dist = Math.cos(el) * r * intensity
            const sx = cx + dist * Math.sin(az)
            const sy = cy - dist * Math.cos(az)

            const srcR = 4 + intensity * 7
            const alpha = 0.45 + intensity * 0.5
            const glowR = srcR * 1.9

            const grd = ctx.createRadialGradient(sx, sy, srcR * 0.35, sx, sy, glowR)
            grd.addColorStop(0, `rgba(255,255,255,${(alpha * 0.26).toFixed(2)})`)
            grd.addColorStop(1, "rgba(255,255,255,0)")
            ctx.fillStyle = grd
            ctx.beginPath()
            ctx.arc(sx, sy, glowR, 0, 2 * Math.PI)
            ctx.fill()

            ctx.fillStyle = `rgba(255,255,255,${alpha.toFixed(2)})`
            ctx.beginPath()
            ctx.arc(sx, sy, srcR, 0, 2 * Math.PI)
            ctx.fill()
        }

        const scaleX = r / 60.0
        const scaleZIn = r / 80.0
        const scaleZOut = r / 28.0
        let rawOffsetX = headX * scaleX
        const invertedZ = headZ
        let rawOffsetZ = invertedZ > 0
            ? invertedZ * scaleZIn
            : invertedZ * scaleZOut

        const maxZ = r * 0.36
        rawOffsetZ = Math.max(-maxZ, Math.min(maxZ, rawOffsetZ))

        const maxDisplace = r * 0.74
        const displaceLen = Math.sqrt(rawOffsetX * rawOffsetX + rawOffsetZ * rawOffsetZ)
        if (displaceLen > maxDisplace) {
            rawOffsetX = rawOffsetX * maxDisplace / displaceLen
            rawOffsetZ = rawOffsetZ * maxDisplace / displaceLen
        }

        const yawRad = headYaw * Math.PI / 180
        const pitchClamp = Math.max(-80, Math.min(80, headPitch))
        const pitchOffset = (pitchClamp / 90) * r * 0.20

        const headW = 10
        const headH = 14
        const noseLen = headH + 7

        ctx.save()
        ctx.translate(cx, cy)
        ctx.translate(rawOffsetX, rawOffsetZ)
        ctx.rotate(yawRad)
        ctx.translate(0, -pitchOffset)

        ctx.fillStyle = "#7B1FA2"
        ctx.beginPath()
        ctx.save()
        ctx.scale(headW / headH, 1)
        ctx.arc(0, 0, headH, 0, 2 * Math.PI)
        ctx.restore()
        ctx.fill()

        ctx.beginPath()
        ctx.moveTo(0, -headH)
        ctx.lineTo(0, -noseLen)
        ctx.strokeStyle = "#E040FB"
        ctx.lineWidth = 2.2
        ctx.lineCap = "round"
        ctx.stroke()

        ctx.restore()
    }
}
