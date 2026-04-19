pragma Singleton
import QtQuick 2.15

// ─────────────────────────────────────────────────────────────────────────────
// Theme — centralised design tokens for the SHT UI.
// All colours, radii, and type scales used across QML files come from here.
// Usage: import "components" then Theme.surface, Theme.accent, etc.
// ─────────────────────────────────────────────────────────────────────────────
QtObject {
    // ── Surface colours ──────────────────────────────────────────────────────
    readonly property color surface:       "#121214"   // primary background
    readonly property color surfaceCard:   "#1C1C1E"   // card / panel background
    readonly property color surfaceInput:  "#2C2C2E"   // text field / combo background
    readonly property color surfaceHover:  "#3A3A3C"   // hover / active secondary

    // ── Accent ───────────────────────────────────────────────────────────────
    readonly property color accent:        "#7B1FA2"   // primary purple
    readonly property color accentHover:   "#9C27B0"   // accent hover
    readonly property color accentDark:    "#6200EA"   // accent gradient end

    // ── Text ─────────────────────────────────────────────────────────────────
    readonly property color textPrimary:   "#FFFFFF"
    readonly property color textSecondary: "#8E8E93"
    readonly property color textMuted:     "#555555"

    // ── Status colours ───────────────────────────────────────────────────────
    readonly property color statusOk:      "#4CAF50"   // green — running / connected
    readonly property color statusWarning: "#FFC107"   // amber — waiting / partial
    readonly property color statusError:   "#FF5252"   // red — error / missing
    readonly property color errorBg:       "#3B1010"   // dark red background for banners

    // ── Border ───────────────────────────────────────────────────────────────
    readonly property color border:        "#3A3A3C"
    readonly property color borderSubtle:  "#2C2C2E"

    // ── Geometry ─────────────────────────────────────────────────────────────
    readonly property int radiusLg:  15    // window corner radius
    readonly property int radiusMd:  10    // card corner radius
    readonly property int radiusSm:   8    // button / input corner radius

    // ── Typography ───────────────────────────────────────────────────────────
    readonly property int fontSizeXs:  10
    readonly property int fontSizeSm:  11
    readonly property int fontSizeMd:  13
    readonly property int fontSizeLg:  15
    readonly property int fontSizeXl:  16
}
