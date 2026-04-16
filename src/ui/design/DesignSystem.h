#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// SHT Design System — Color palette, typography, spacing and layout tokens.
//
// All colors are in ImGui's packed ABGR format (ImU32) unless noted otherwise.
// ImVec4 variants (R,G,B,A) are also provided for use in ImGui style tables.
// ─────────────────────────────────────────────────────────────────────────────

#include "imgui.h"
#include <cstdint>

namespace sht::ds {

// ─────────────────────────────────────────────────────────────────────────────
// Window / layout constants
// ─────────────────────────────────────────────────────────────────────────────
inline constexpr int kWindowWidth  = 800;
inline constexpr int kWindowHeight = 600;

inline constexpr float kNavBarHeight     = 48.0f;
inline constexpr float kStatusBarHeight  = 28.0f;
inline constexpr float kMargin           = 16.0f;
inline constexpr float kCardPadding      = 14.0f;
inline constexpr float kCardRounding     = 8.0f;
inline constexpr float kButtonRounding   = 6.0f;
inline constexpr float kInputRounding    = 5.0f;
inline constexpr float kGapSmall         = 6.0f;
inline constexpr float kGapMedium        = 12.0f;
inline constexpr float kGapLarge         = 20.0f;

// ─────────────────────────────────────────────────────────────────────────────
// Color palette — ImVec4 (R, G, B, A)
// ─────────────────────────────────────────────────────────────────────────────
inline constexpr ImVec4 kColorBgBase       = { 0.051f, 0.051f, 0.078f, 1.000f }; // #0D0D14
inline constexpr ImVec4 kColorBgSurface    = { 0.078f, 0.078f, 0.118f, 1.000f }; // #141420
inline constexpr ImVec4 kColorBgElevated   = { 0.110f, 0.110f, 0.180f, 1.000f }; // #1C1C2E
inline constexpr ImVec4 kColorBgPopup      = { 0.090f, 0.090f, 0.145f, 1.000f }; // #171724

inline constexpr ImVec4 kColorPurplePrimary = { 0.486f, 0.227f, 0.929f, 1.000f }; // #7C3AED
inline constexpr ImVec4 kColorPurpleHover   = { 0.427f, 0.157f, 0.851f, 1.000f }; // #6D28D9
inline constexpr ImVec4 kColorPurpleActive  = { 0.365f, 0.114f, 0.729f, 1.000f }; // #5D1DBA
inline constexpr ImVec4 kColorPurpleMuted   = { 0.298f, 0.114f, 0.584f, 0.600f }; // #4C1D95@60%
inline constexpr ImVec4 kColorPurpleGlow    = { 0.655f, 0.545f, 0.980f, 1.000f }; // #A78BFA
inline constexpr ImVec4 kColorPurpleDim     = { 0.220f, 0.090f, 0.440f, 1.000f }; // #381670

inline constexpr ImVec4 kColorSuccess       = { 0.063f, 0.725f, 0.506f, 1.000f }; // #10B981
inline constexpr ImVec4 kColorWarning       = { 0.961f, 0.620f, 0.043f, 1.000f }; // #F59E0B
inline constexpr ImVec4 kColorError         = { 0.937f, 0.267f, 0.267f, 1.000f }; // #EF4444
inline constexpr ImVec4 kColorInfo          = { 0.227f, 0.569f, 0.929f, 1.000f }; // #3A91ED

inline constexpr ImVec4 kColorTextPrimary   = { 0.945f, 0.961f, 0.988f, 1.000f }; // #F1F5F9
inline constexpr ImVec4 kColorTextSecondary = { 0.580f, 0.639f, 0.722f, 1.000f }; // #94A3B8
inline constexpr ImVec4 kColorTextMuted     = { 0.278f, 0.337f, 0.412f, 1.000f }; // #475569
inline constexpr ImVec4 kColorTextDisabled  = { 0.200f, 0.220f, 0.270f, 1.000f }; // #333445

inline constexpr ImVec4 kColorBorder        = { 0.176f, 0.176f, 0.267f, 1.000f }; // #2D2D44
inline constexpr ImVec4 kColorBorderFocus   = { 0.486f, 0.227f, 0.929f, 0.800f }; // purple@80%

// ─────────────────────────────────────────────────────────────────────────────
// Packed ImU32 helpers (ABGR byte order used by ImDrawList)
// ─────────────────────────────────────────────────────────────────────────────
inline ImU32 toU32(ImVec4 c) noexcept {
    return IM_COL32(
        static_cast<int>(c.x * 255.0f),
        static_cast<int>(c.y * 255.0f),
        static_cast<int>(c.z * 255.0f),
        static_cast<int>(c.w * 255.0f)
    );
}

inline constexpr ImU32 kU32BgBase         = IM_COL32( 13,  13,  20, 255);
inline constexpr ImU32 kU32BgSurface      = IM_COL32( 20,  20,  32, 255);
inline constexpr ImU32 kU32BgElevated     = IM_COL32( 28,  28,  46, 255);
inline constexpr ImU32 kU32PurplePrimary  = IM_COL32(124,  58, 237, 255);
inline constexpr ImU32 kU32PurpleGlow     = IM_COL32(167, 139, 250, 255);
inline constexpr ImU32 kU32PurpleMuted    = IM_COL32( 76,  29, 149, 153);
inline constexpr ImU32 kU32Success        = IM_COL32( 16, 185, 129, 255);
inline constexpr ImU32 kU32Warning        = IM_COL32(245, 158,  11, 255);
inline constexpr ImU32 kU32Error          = IM_COL32(239,  68,  68, 255);
inline constexpr ImU32 kU32TextPrimary    = IM_COL32(241, 245, 249, 255);
inline constexpr ImU32 kU32TextSecondary  = IM_COL32(148, 163, 184, 255);
inline constexpr ImU32 kU32TextMuted      = IM_COL32( 71,  85, 105, 255);
inline constexpr ImU32 kU32Border         = IM_COL32( 45,  45,  68, 255);
inline constexpr ImU32 kU32BorderFocus    = IM_COL32(124,  58, 237, 204);
inline constexpr ImU32 kU32Transparent    = IM_COL32(  0,   0,   0,   0);

// ─────────────────────────────────────────────────────────────────────────────
// Font size indices (referenced by Theme.cpp)
// ─────────────────────────────────────────────────────────────────────────────
inline constexpr float kFontSizeSmall   = 11.0f;
inline constexpr float kFontSizeBody    = 13.0f;
inline constexpr float kFontSizeLabel   = 12.0f;
inline constexpr float kFontSizeTitle   = 16.0f;
inline constexpr float kFontSizeHero    = 24.0f;

} // namespace sht::ds
