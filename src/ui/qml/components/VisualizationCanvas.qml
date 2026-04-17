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
    // Head position from OpenTrack (centimetres). X=lateral, Y=vertical, Z=depth/forward.
    property real  headX:        0.0
    property real  headY:        0.0
    property real  headZ:        0.0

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

        const cx = width  / 2
        const cy = height / 2
        const r  = Math.min(width, height) / 2 - 10

        // Background
        ctx.fillStyle = "#000000"
        ctx.fillRect(0, 0, width, height)

        // ── Concentric distance rings with labels ─────────────────────────────
        // Ring 1 = Próximo (~33 %), Ring 2 = Médio (~66 %), Ring 3 = Distante (100 %)
        const ringLabels = ["Dist.", "Méd.", "Próx."]
        ctx.font = "8px sans-serif"
        ctx.textAlign = "left"
        for (let i = 1; i <= 3; i++) {
            const rr = r * i / 3
            ctx.beginPath()
            ctx.arc(cx, cy, rr, 0, 2 * Math.PI)
            ctx.strokeStyle = i === 3 ? "#2A2A2A" : "#1E1E1E"
            ctx.lineWidth   = 1
            ctx.stroke()
            // Label at top-right of each ring
            ctx.fillStyle = "#3A3A3C"
            ctx.fillText(ringLabels[i - 1], cx + rr * 0.72, cy - rr * 0.72)
        }

        // Cross-hairs
        ctx.strokeStyle = "#1E1E1E"
        ctx.lineWidth = 1
        ctx.beginPath(); ctx.moveTo(cx, cy - r); ctx.lineTo(cx, cy + r); ctx.stroke()
        ctx.beginPath(); ctx.moveTo(cx - r, cy); ctx.lineTo(cx + r, cy); ctx.stroke()

        // ── 7.1 Speaker icons ─────────────────────────────────────────────────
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
            ctx.beginPath()
            ctx.arc(sx, sy, sz, 0, 2 * Math.PI)
            ctx.fillStyle = "#141414"
            ctx.fill()
            ctx.strokeStyle = "#3A3A3C"
            ctx.lineWidth = 1
            ctx.stroke()
            for (let ring = 1; ring <= 3; ring++) {
                ctx.beginPath()
                ctx.arc(sx, sy, sz * (0.75 - ring * 0.18), 0, 2 * Math.PI)
                ctx.strokeStyle = "#2C2C2E"
                ctx.lineWidth = 0.8
                ctx.stroke()
            }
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

        // ── Sound sources ────────────────────────────────────────────────────
        // • Position : azimuth + elevation projected onto 2-D disc
        //              (elevation > 0 → source moves toward centre)
        // • Size     : 4-16 px — larger dot = louder / closer
        // • Opacity  : 40-100 % — brighter = louder / closer
        // • Glow halo: radial gradient aura proportional to intensity
        // • Elev. ring: cyan outline when source is above/below the horizon
        for (let s = 0; s < radarSources.length; s++) {
            const src       = radarSources[s]
            const az        = (src.azimuth   || 0) * Math.PI / 180
            const el        = (src.elevation  || 0) * Math.PI / 180
            const intensity = Math.max(0.05, Math.min(1.0, src.intensity || 0.5))

            // Radial distance on the 2-D disc:
            //   high intensity + low elevation → outer rings (close, at-ear-level)
            //   low  intensity + high elevation → inner rings (far or overhead)
            const dist = Math.cos(el) * r * intensity
            const sx   = cx + dist * Math.sin(az)
            const sy   = cy - dist * Math.cos(az)

            const srcR   = 4 + intensity * 12          // 4 px (far) … 16 px (close)
            const alpha  = 0.4 + intensity * 0.6       // 0.4 (far) … 1.0 (close)
            const glowR  = srcR * 2.4

            // Proximity glow halo
            const grd = ctx.createRadialGradient(sx, sy, srcR * 0.5, sx, sy, glowR)
            grd.addColorStop(0, `rgba(255,255,255,${(alpha * 0.3).toFixed(2)})`)
            grd.addColorStop(1, "rgba(255,255,255,0)")
            ctx.fillStyle = grd
            ctx.beginPath()
            ctx.arc(sx, sy, glowR, 0, 2 * Math.PI)
            ctx.fill()

            // Core dot
            ctx.fillStyle = `rgba(255,255,255,${alpha.toFixed(2)})`
            ctx.beginPath()
            ctx.arc(sx, sy, srcR, 0, 2 * Math.PI)
            ctx.fill()

            // Elevation ring — cyan halo when source is elevated (not at ear level)
            const elevAbs = Math.abs(Math.sin(el))
            if (elevAbs > 0.08) {
                ctx.strokeStyle = `rgba(100,200,255,${(elevAbs * 0.7).toFixed(2)})`
                ctx.lineWidth   = 1.5
                ctx.beginPath()
                ctx.arc(sx, sy, srcR + 3, 0, 2 * Math.PI)
                ctx.stroke()
            }
        }

        // ── Head icon — position offset + yaw rotation + pitch forward/back ────
        // • headX/headZ: physical head position in cm → offset the icon on the canvas
        //   Asymmetric scaling: approach (Z<0) range ~80 cm, retreat (Z>0) range ~20 cm.
        //   We use separate scales per direction so both extremes map to ≈ radius*0.7.
        //   Combined displacement is then clamped so the icon never leaves the radar.
        // • yaw   : rotates the whole head icon + nose line clockwise
        // • pitch : offsets the icon along the nose axis
        const scaleX      = r / 60.0
        const scaleZIn    = r / 80.0
        const scaleZOut   = r / 25.0
        let rawOffsetX    = headX * scaleX
        const invertedZ   = headZ
        let rawOffsetZ    = invertedZ > 0
                              ? invertedZ *  scaleZIn
                              : invertedZ *  scaleZOut

        // Z (forward/back) limited to ±10 % of radar radius
        const maxZ = r * 0.10
        rawOffsetZ = Math.max(-maxZ, Math.min(maxZ, rawOffsetZ))

        // Clamp combined displacement so icon stays within 80 % of radar radius
        const maxDisplace = r * 0.80
        const displaceLen = Math.sqrt(rawOffsetX * rawOffsetX + rawOffsetZ * rawOffsetZ)
        if (displaceLen > maxDisplace) {
            rawOffsetX = rawOffsetX * maxDisplace / displaceLen
            rawOffsetZ = rawOffsetZ * maxDisplace / displaceLen
        }
        const posOffsetX = rawOffsetX
        const posOffsetZ = rawOffsetZ

        const yawRad     = headYaw   * Math.PI / 180
        const pitchClamp = Math.max(-80, Math.min(80, headPitch))
        const pitchOffset = (pitchClamp / 90) * r * 0.35  // max ≈ 35 % of radius

        const headW  = 10
        const headH  = 14
        const noseLen = headH + 8

        ctx.save()
        ctx.translate(cx, cy)
        ctx.translate(posOffsetX, posOffsetZ)     // physical position in world space
        ctx.rotate(yawRad)
        ctx.translate(0, -pitchOffset)            // shift along forward axis in head-space

        // Head body (ellipse via x-scale trick)
        ctx.fillStyle = "#7B1FA2"
        ctx.beginPath()
        ctx.save()
        ctx.scale(headW / headH, 1)
        ctx.arc(0, 0, headH, 0, 2 * Math.PI)
        ctx.restore()
        ctx.fill()

        // Nose direction line
        ctx.beginPath()
        ctx.moveTo(0, -headH)
        ctx.lineTo(0, -noseLen)
        ctx.strokeStyle = "#E040FB"
        ctx.lineWidth   = 2.5
        ctx.lineCap     = "round"
        ctx.stroke()

        // Pitch tilt indicator — small horizontal bar below the head ellipse.
        // Bar length scales with |pitch|; colour shifts warm (up) ↔ cool (down).
        const barHalfLen = headW * 0.9
        const barY       = headH + 5
        const pitchNorm  = pitchClamp / 80           // -1 … +1
        const barColor   = pitchNorm >= 0
            ? `rgba(255,${Math.round(140 - pitchNorm * 100)},50,0.85)`   // warm orange→red (up)
            : `rgba(50,${Math.round(140 + pitchNorm * -100)},255,0.85)`  // cool blue (down)
        ctx.beginPath()
        ctx.moveTo(-barHalfLen, barY)
        ctx.lineTo( barHalfLen * Math.abs(pitchNorm), barY)
        ctx.strokeStyle = barColor
        ctx.lineWidth   = 2
        ctx.lineCap     = "round"
        ctx.stroke()

        ctx.restore()

        // ── Position HUD (bottom-left) ────────────────────────────────────────
        // Shows the raw OpenTrack position data in cm for reference.
        ctx.font      = "9px monospace"
        ctx.textAlign = "left"
        ctx.fillStyle = "#4A4A4C"
        ctx.fillText(`X:${headX.toFixed(1)} Y:${headY.toFixed(1)} Z:${headZ.toFixed(1)} cm`,
                     6, height - 6)
    }
}
