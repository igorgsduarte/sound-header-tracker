#include "ui/design/Theme.h"
#include "ui/design/DesignSystem.h"

#include "imgui.h"

namespace sht::ds {

void applyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    // ── Rounding ─────────────────────────────────────────────────────────────
    style.WindowRounding    = kCardRounding;
    style.ChildRounding     = kCardRounding;
    style.FrameRounding     = kInputRounding;
    style.GrabRounding      = 4.0f;
    style.PopupRounding     = kCardRounding;
    style.ScrollbarRounding = 4.0f;
    style.TabRounding       = 6.0f;

    // ── Borders & padding ────────────────────────────────────────────────────
    style.WindowBorderSize  = 1.0f;
    style.ChildBorderSize   = 1.0f;
    style.FrameBorderSize   = 1.0f;
    style.PopupBorderSize   = 1.0f;
    style.TabBorderSize     = 0.0f;

    style.WindowPadding     = { kCardPadding, kCardPadding };
    style.FramePadding      = { 10.0f, 6.0f };
    style.ItemSpacing       = { kGapSmall, kGapSmall };
    style.ItemInnerSpacing  = { 6.0f, 4.0f };
    style.IndentSpacing     = 18.0f;
    style.ScrollbarSize     = 10.0f;
    style.GrabMinSize       = 8.0f;

    style.ButtonTextAlign   = { 0.5f, 0.5f };
    style.SelectableTextAlign = { 0.0f, 0.5f };

    // ── Color palette ────────────────────────────────────────────────────────
    auto* c = style.Colors;

    c[ImGuiCol_WindowBg]             = kColorBgBase;
    c[ImGuiCol_ChildBg]              = kColorBgSurface;
    c[ImGuiCol_PopupBg]              = kColorBgPopup;

    c[ImGuiCol_Border]               = kColorBorder;
    c[ImGuiCol_BorderShadow]         = { 0.0f, 0.0f, 0.0f, 0.0f };

    c[ImGuiCol_FrameBg]              = kColorBgElevated;
    c[ImGuiCol_FrameBgHovered]       = { 0.14f, 0.14f, 0.22f, 1.0f };
    c[ImGuiCol_FrameBgActive]        = { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, 0.25f };

    c[ImGuiCol_TitleBg]              = kColorBgBase;
    c[ImGuiCol_TitleBgActive]        = kColorBgBase;
    c[ImGuiCol_TitleBgCollapsed]     = kColorBgBase;
    c[ImGuiCol_MenuBarBg]            = kColorBgSurface;

    c[ImGuiCol_ScrollbarBg]          = kColorBgBase;
    c[ImGuiCol_ScrollbarGrab]        = kColorPurpleDim;
    c[ImGuiCol_ScrollbarGrabHovered] = kColorPurpleMuted;
    c[ImGuiCol_ScrollbarGrabActive]  = kColorPurplePrimary;

    c[ImGuiCol_CheckMark]            = kColorPurpleGlow;
    c[ImGuiCol_SliderGrab]           = kColorPurplePrimary;
    c[ImGuiCol_SliderGrabActive]     = kColorPurpleGlow;

    c[ImGuiCol_Button]               = { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, 0.9f };
    c[ImGuiCol_ButtonHovered]        = kColorPurpleHover;
    c[ImGuiCol_ButtonActive]         = kColorPurpleActive;

    c[ImGuiCol_Header]               = { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, 0.35f };
    c[ImGuiCol_HeaderHovered]        = { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, 0.55f };
    c[ImGuiCol_HeaderActive]         = kColorPurplePrimary;

    c[ImGuiCol_Separator]            = kColorBorder;
    c[ImGuiCol_SeparatorHovered]     = kColorPurpleMuted;
    c[ImGuiCol_SeparatorActive]      = kColorPurplePrimary;

    c[ImGuiCol_ResizeGrip]           = kColorPurpleDim;
    c[ImGuiCol_ResizeGripHovered]    = kColorPurpleHover;
    c[ImGuiCol_ResizeGripActive]     = kColorPurplePrimary;

    c[ImGuiCol_Tab]                  = kColorBgElevated;
    c[ImGuiCol_TabHovered]           = { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, 0.60f };
    c[ImGuiCol_TabSelected]          = kColorPurplePrimary;
    c[ImGuiCol_TabSelectedOverline]  = kColorPurpleGlow;
    c[ImGuiCol_TabDimmed]            = kColorBgSurface;
    c[ImGuiCol_TabDimmedSelected]    = kColorBgElevated;

    c[ImGuiCol_PlotLines]            = kColorPurpleGlow;
    c[ImGuiCol_PlotLinesHovered]     = kColorPurplePrimary;
    c[ImGuiCol_PlotHistogram]        = kColorPurplePrimary;
    c[ImGuiCol_PlotHistogramHovered] = kColorPurpleGlow;

    c[ImGuiCol_TableHeaderBg]        = kColorBgElevated;
    c[ImGuiCol_TableBorderStrong]    = kColorBorder;
    c[ImGuiCol_TableBorderLight]     = { kColorBorder.x, kColorBorder.y, kColorBorder.z, 0.40f };
    c[ImGuiCol_TableRowBg]           = { 0.0f, 0.0f, 0.0f, 0.0f };
    c[ImGuiCol_TableRowBgAlt]        = { 1.0f, 1.0f, 1.0f, 0.03f };

    c[ImGuiCol_TextSelectedBg]       = { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, 0.35f };

    c[ImGuiCol_DragDropTarget]       = kColorPurpleGlow;

    c[ImGuiCol_NavCursor]            = kColorPurpleGlow;
    c[ImGuiCol_NavWindowingHighlight]= kColorPurpleGlow;
    c[ImGuiCol_NavWindowingDimBg]    = { 0.0f, 0.0f, 0.0f, 0.5f };

    c[ImGuiCol_ModalWindowDimBg]     = { 0.0f, 0.0f, 0.0f, 0.6f };

    c[ImGuiCol_Text]                 = kColorTextPrimary;
    c[ImGuiCol_TextDisabled]         = kColorTextDisabled;
}

} // namespace sht::ds
