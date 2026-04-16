#include "ui/design/RadarComponent.h"
#include "ui/design/DesignSystem.h"

#include "imgui.h"
#include "imgui_internal.h"

#include <cmath>
#include <numbers>

namespace sht::ds {

namespace {

constexpr float kPi      = std::numbers::pi_v<float>;
constexpr float kTwoPi   = 2.0f * kPi;
constexpr float kDeg2Rad = kPi / 180.0f;

// Map azimuth (degrees, 0=front, +left convention) to screen angle.
// Screen: 0 rad = right (+X), measured clockwise.
// We want yaw=0 -> up, yaw=90 -> left.
inline float azimuthToScreenAngle(float azimuthDeg, float headYawDeg) {
    // Rotate source by -headYaw so the radar is world-locked (head at top center).
    const float a = (azimuthDeg - headYawDeg) * kDeg2Rad;
    // Convert: 0=front=up=-pi/2 in screen space
    return -kPi * 0.5f + a;
}

// Source colors per slot (ABGR)
constexpr ImU32 kSourceColors[] = {
    IM_COL32(167, 139, 250, 230), // purple glow
    IM_COL32( 16, 185, 129, 230), // green
    IM_COL32(245, 158,  11, 230), // amber
    IM_COL32( 58, 145, 237, 230), // blue
    IM_COL32(239,  68,  68, 230), // red
    IM_COL32( 20, 220, 200, 230), // teal
    IM_COL32(250, 160,  80, 230), // orange
    IM_COL32(200, 100, 250, 230), // pink
};
constexpr int kNumSourceColors = static_cast<int>(sizeof(kSourceColors) / sizeof(kSourceColors[0]));

} // namespace

void DrawSpatialRadar(const SpatialRadarViewModel& vm, float size) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 cursor = ImGui::GetCursorScreenPos();

    if (size <= 0.0f) {
        const float avail = ImGui::GetContentRegionAvail().x;
        size = avail < 240.0f ? avail : 240.0f;
    }

    const float radius  = size * 0.5f;
    const ImVec2 center = { cursor.x + radius, cursor.y + radius };

    // ── Background circle ───────────────────────────────────────────────────
    draw->AddCircleFilled(center, radius, kU32BgElevated, 64);
    draw->AddCircle(center, radius, vm.hasValidTracker ? kU32PurpleMuted : kU32TextMuted, 64, 1.5f);

    // ── Distance rings ──────────────────────────────────────────────────────
    for (int i = 1; i <= 3; ++i) {
        const float r = radius * (static_cast<float>(i) / 4.0f);
        draw->AddCircle(center, r, IM_COL32(45, 45, 68, 80), 48, 0.8f);
    }

    // ── Crosshair lines ─────────────────────────────────────────────────────
    const ImU32 lineCol = IM_COL32(45, 45, 68, 100);
    draw->AddLine({ center.x - radius, center.y }, { center.x + radius, center.y }, lineCol, 0.8f);
    draw->AddLine({ center.x, center.y - radius }, { center.x, center.y + radius }, lineCol, 0.8f);

    // ── Cardinal labels ─────────────────────────────────────────────────────
    const float labelOffset = radius - 10.0f;
    const ImU32 labelColor = IM_COL32(71, 85, 105, 200);
    // N (front / top)
    draw->AddText({ center.x - 4.0f, center.y - labelOffset - 8.0f }, labelColor, "N");
    // S
    draw->AddText({ center.x - 4.0f, center.y + labelOffset       }, labelColor, "S");
    // E (right)
    draw->AddText({ center.x + labelOffset - 2.0f, center.y - 7.0f }, labelColor, "E");
    // W (left)
    draw->AddText({ center.x - labelOffset - 8.0f, center.y - 7.0f }, labelColor, "W");

    // ── Sound sources ────────────────────────────────────────────────────────
    if (vm.enabled) {
        int colorIdx = 0;
        for (const auto& src : vm.sources) {
            const float angle = azimuthToScreenAngle(src.azimuthDeg, vm.headOrientation.yaw);
            // Distance cue: full intensity = edge, zero = center (modest effect)
            const float distFactor = 0.45f + 0.50f * src.intensity;
            const float sx = center.x + std::cos(angle) * radius * distFactor;
            const float sy = center.y + std::sin(angle) * radius * distFactor;

            const ImU32 srcColor = kSourceColors[colorIdx % kNumSourceColors];
            const float dotR = 4.0f + src.intensity * 4.0f;

            // Outer glow ring
            draw->AddCircle({ sx, sy }, dotR + 3.0f, srcColor & 0x44FFFFFF, 24, 1.0f);
            draw->AddCircleFilled({ sx, sy }, dotR, srcColor, 24);

            ++colorIdx;
        }
    }

    // ── Head indicator ────────────────────────────────────────────────────────
    if (vm.hasValidTracker) {
        const float yawRad = vm.headOrientation.yaw * kDeg2Rad;
        // Arrow points in the yaw direction from center; yaw=0 -> north -> screen up
        const float screenAngle = -kPi * 0.5f + yawRad;
        const float arrowLen    = radius * 0.36f;
        const float arrowWide   = radius * 0.12f;

        const float tipX = center.x + std::cos(screenAngle) * arrowLen;
        const float tipY = center.y + std::sin(screenAngle) * arrowLen;
        const float lX   = center.x + std::cos(screenAngle + 2.4f) * arrowWide;
        const float lY   = center.y + std::sin(screenAngle + 2.4f) * arrowWide;
        const float rX   = center.x + std::cos(screenAngle - 2.4f) * arrowWide;
        const float rY   = center.y + std::sin(screenAngle - 2.4f) * arrowWide;

        // Glow effect
        draw->AddTriangleFilled({ tipX, tipY }, { lX, lY }, { rX, rY },
                                IM_COL32(167, 139, 250, 60));
        draw->AddTriangleFilled({ tipX, tipY }, { lX, lY }, { rX, rY },
                                kU32PurpleGlow);
        draw->AddTriangle({ tipX, tipY }, { lX, lY }, { rX, rY },
                          IM_COL32(220, 200, 255, 200), 1.2f);

        // Center dot
        draw->AddCircleFilled(center, 4.0f, kU32PurpleGlow, 16);
        draw->AddCircle(center, 6.0f, IM_COL32(167, 139, 250, 100), 16, 1.0f);
    } else {
        // No tracker: grey crosshair dot
        draw->AddCircleFilled(center, 5.0f, kU32TextMuted, 16);
    }

    // ── No-tracker overlay ───────────────────────────────────────────────────
    if (!vm.hasValidTracker) {
        draw->AddRectFilled(cursor, { cursor.x + size, cursor.y + size },
                            IM_COL32(0, 0, 0, 80), radius);
        const char* msg = "No tracker";
        const ImVec2 msgSize = ImGui::CalcTextSize(msg);
        draw->AddText({ center.x - msgSize.x * 0.5f, center.y - msgSize.y * 0.5f },
                      kU32TextMuted, msg);
    }

    // Advance cursor past the radar square + small margin
    ImGui::Dummy({ size, size });
}

} // namespace sht::ds
