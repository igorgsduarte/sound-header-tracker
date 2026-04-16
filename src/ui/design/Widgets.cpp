#include "ui/design/Widgets.h"
#include "ui/design/DesignSystem.h"

#include "imgui.h"
#include "imgui_internal.h"

#include <cstdio>
#include <cstring>
#include <string>

namespace sht::ds {

namespace {

// Helper: push a tinted button color triple (normal, hovered, active).
void pushButtonColors(ImVec4 normal, ImVec4 hovered, ImVec4 active) {
    ImGui::PushStyleColor(ImGuiCol_Button,        normal);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hovered);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  active);
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
// StatusChip
// ─────────────────────────────────────────────────────────────────────────────
void StatusChip(std::string_view label, ChipVariant variant) {
    ImVec4 color;
    switch (variant) {
        case ChipVariant::Success: color = kColorSuccess; break;
        case ChipVariant::Warning: color = kColorWarning; break;
        case ChipVariant::Error:   color = kColorError;   break;
        case ChipVariant::Info:    color = kColorInfo;    break;
        default:                   color = kColorTextMuted; break;
    }

    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    const float radius = 5.0f;
    draw->AddCircleFilled({ pos.x + radius, pos.y + ImGui::GetTextLineHeight() * 0.5f },
                          radius, toU32(color));
    ImGui::Dummy({ radius * 2.0f + 6.0f, ImGui::GetTextLineHeight() });
    ImGui::SameLine(0, 0);
    ImGui::TextColored(color, "%.*s", static_cast<int>(label.size()), label.data());
}

// ─────────────────────────────────────────────────────────────────────────────
// StatusLed
// ─────────────────────────────────────────────────────────────────────────────
void StatusLed(bool active, std::string_view tooltip) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    const float r = 5.0f;
    const float cy = pos.y + ImGui::GetTextLineHeight() * 0.5f;
    const ImU32 color = active ? kU32Success : kU32TextMuted;
    draw->AddCircleFilled({ pos.x + r, cy }, r, color);
    if (active) {
        draw->AddCircle({ pos.x + r, cy }, r + 2.5f, IM_COL32(16, 185, 129, 60), 0, 1.5f);
    }
    ImGui::Dummy({ r * 2.0f, ImGui::GetTextLineHeight() });
    if (!tooltip.empty() && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%.*s", static_cast<int>(tooltip.size()), tooltip.data());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Buttons
// ─────────────────────────────────────────────────────────────────────────────
bool PrimaryButton(std::string_view label, bool enabled, float width) {
    const float w = (width > 0.0f) ? width : ImGui::GetContentRegionAvail().x;
    if (!enabled) {
        ImGui::PushStyleColor(ImGuiCol_Button,        { 0.15f, 0.10f, 0.22f, 0.55f });
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, { 0.15f, 0.10f, 0.22f, 0.55f });
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  { 0.15f, 0.10f, 0.22f, 0.55f });
        ImGui::PushStyleColor(ImGuiCol_Text, kColorTextDisabled);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kButtonRounding);
        ImGui::Button(label.data(), { w, 34.0f });
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(4);
        return false;
    }
    pushButtonColors(kColorPurplePrimary, kColorPurpleHover, kColorPurpleActive);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kButtonRounding);
    const bool clicked = ImGui::Button(label.data(), { w, 34.0f });
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    return clicked;
}

bool SecondaryButton(std::string_view label, bool enabled, float width) {
    const float w = (width > 0.0f) ? width : ImGui::GetContentRegionAvail().x;
    ImVec4 textColor = enabled ? kColorPurpleGlow : kColorTextDisabled;
    ImVec4 bgNormal  = { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, enabled ? 0.12f : 0.04f };
    ImVec4 bgHovered = { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, enabled ? 0.22f : 0.04f };
    ImVec4 bgActive  = { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, enabled ? 0.35f : 0.04f };
    pushButtonColors(bgNormal, bgHovered, bgActive);
    ImGui::PushStyleColor(ImGuiCol_Text, textColor);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kButtonRounding);
    const bool clicked = ImGui::Button(label.data(), { w, 34.0f }) && enabled;
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(4);
    return clicked;
}

bool DangerButton(std::string_view label, bool enabled, float width) {
    const float w = (width > 0.0f) ? width : 0.0f;
    if (!enabled) {
        ImGui::PushStyleColor(ImGuiCol_Button,        { 0.25f, 0.08f, 0.08f, 0.55f });
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, { 0.25f, 0.08f, 0.08f, 0.55f });
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  { 0.25f, 0.08f, 0.08f, 0.55f });
        ImGui::PushStyleColor(ImGuiCol_Text, kColorTextDisabled);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kButtonRounding);
        ImGui::Button(label.data(), { w, 34.0f });
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(4);
        return false;
    }
    pushButtonColors(
        { kColorError.x, kColorError.y, kColorError.z, 0.75f },
        { kColorError.x, kColorError.y, kColorError.z, 0.90f },
        { kColorError.x * 0.8f, kColorError.y * 0.8f, kColorError.z * 0.8f, 1.0f }
    );
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kButtonRounding);
    const bool clicked = ImGui::Button(label.data(), { w, 34.0f });
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    return clicked;
}

bool GhostButton(std::string_view label, bool enabled, float width) {
    const float w = (width > 0.0f) ? width : 0.0f;
    pushButtonColors(
        { 0.0f, 0.0f, 0.0f, 0.0f },
        { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, 0.18f },
        { kColorPurplePrimary.x, kColorPurplePrimary.y, kColorPurplePrimary.z, 0.30f }
    );
    ImGui::PushStyleColor(ImGuiCol_Text, enabled ? kColorTextSecondary : kColorTextDisabled);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, kButtonRounding);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    const bool clicked = ImGui::Button(label.data(), { w, 34.0f }) && enabled;
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(4);
    return clicked;
}

// ─────────────────────────────────────────────────────────────────────────────
// ToggleSwitch
// ─────────────────────────────────────────────────────────────────────────────
bool ToggleSwitch(std::string_view label, bool& value) {
    const float width  = 36.0f;
    const float height = 20.0f;
    const float radius = height * 0.5f;

    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton(label.data(), { width + ImGui::CalcTextSize(label.data()).x + 8.0f, height });
    const bool clicked = ImGui::IsItemClicked();
    if (clicked) value = !value;

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImU32 trackColor = value ? kU32PurplePrimary : kU32TextMuted;
    const ImU32 knobColor  = kU32TextPrimary;

    draw->AddRectFilled({ pos.x, pos.y }, { pos.x + width, pos.y + height }, trackColor, radius);
    const float knobX = value ? pos.x + width - radius : pos.x + radius;
    draw->AddCircleFilled({ knobX, pos.y + radius }, radius - 2.0f, knobColor);
    ImGui::SameLine(0, 8.0f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (height - ImGui::GetTextLineHeight()) * 0.5f - 1.0f);
    ImGui::TextUnformatted(label.data(), label.data() + label.size());

    return clicked;
}

// ─────────────────────────────────────────────────────────────────────────────
// Card
// ─────────────────────────────────────────────────────────────────────────────
bool BeginCard(std::string_view title, ImVec2 size) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, kColorBgSurface);
    ImGui::PushStyleColor(ImGuiCol_Border,  kColorBorder);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, kCardRounding);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);

    const bool visible = ImGui::BeginChild(title.empty() ? "##card" : title.data(), size, ImGuiChildFlags_Borders);
    if (visible && !title.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, kColorTextSecondary);
        ImGui::TextUnformatted(title.data(), title.data() + title.size());
        ImGui::PopStyleColor();
        ImGui::Separator();
        ImGui::Spacing();
    }
    return visible;
}

void EndCard() {
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);
}

// ─────────────────────────────────────────────────────────────────────────────
// Sliders
// ─────────────────────────────────────────────────────────────────────────────
bool LabeledSliderFloat(std::string_view label, float& value, float vmin, float vmax,
                        std::string_view format, std::string_view tooltip) {
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,       kColorPurplePrimary);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, kColorPurpleGlow);
    ImGui::TextColored(kColorTextSecondary, "%.*s", static_cast<int>(label.size()), label.data());
    ImGui::SameLine();
    const float labelWidth = ImGui::CalcTextSize(label.data()).x + 8.0f;
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    const std::string id = std::string("##sl_") + std::string(label);
    const bool changed = ImGui::SliderFloat(id.c_str(), &value, vmin, vmax,
                                            format.empty() ? "%.2f" : format.data());
    if (!tooltip.empty() && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%.*s", static_cast<int>(tooltip.size()), tooltip.data());
    }
    ImGui::PopStyleColor(2);
    return changed;
}

bool LabeledSliderInt(std::string_view label, int& value, int vmin, int vmax,
                      std::string_view tooltip) {
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,       kColorPurplePrimary);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, kColorPurpleGlow);
    ImGui::TextColored(kColorTextSecondary, "%.*s", static_cast<int>(label.size()), label.data());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    const std::string id = std::string("##sli_") + std::string(label);
    const bool changed = ImGui::SliderInt(id.c_str(), &value, vmin, vmax);
    if (!tooltip.empty() && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%.*s", static_cast<int>(tooltip.size()), tooltip.data());
    }
    ImGui::PopStyleColor(2);
    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// LabeledInputText
// ─────────────────────────────────────────────────────────────────────────────
bool LabeledInputText(std::string_view label, char* buf, std::size_t bufSize,
                      ImGuiInputTextFlags flags) {
    ImGui::TextColored(kColorTextSecondary, "%.*s", static_cast<int>(label.size()), label.data());
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    const std::string id = std::string("##it_") + std::string(label);
    return ImGui::InputText(id.c_str(), buf, bufSize, flags);
}

// ─────────────────────────────────────────────────────────────────────────────
// SectionHeader
// ─────────────────────────────────────────────────────────────────────────────
void SectionHeader(std::string_view title) {
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text, kColorTextSecondary);
    ImGui::TextUnformatted(title.data(), title.data() + title.size());
    ImGui::PopStyleColor();
    ImGui::PushStyleColor(ImGuiCol_Separator, kColorBorder);
    ImGui::Separator();
    ImGui::PopStyleColor();
    ImGui::Spacing();
}

// ─────────────────────────────────────────────────────────────────────────────
// ProgressBar
// ─────────────────────────────────────────────────────────────────────────────
void ProgressBar(float fraction, float height) {
    const float width = ImGui::GetContentRegionAvail().x;
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();

    // Track
    draw->AddRectFilled(pos, { pos.x + width, pos.y + height },
                        kU32BgElevated, height * 0.5f);
    // Fill
    const float fillW = width * fraction;
    if (fillW > 0.0f) {
        // Gradient fill from purple to glow
        draw->AddRectFilledMultiColor(
            pos, { pos.x + fillW, pos.y + height },
            kU32PurplePrimary, kU32PurpleGlow, kU32PurpleGlow, kU32PurplePrimary
        );
    }
    ImGui::Dummy({ width, height + 4.0f });
}

// ─────────────────────────────────────────────────────────────────────────────
// ChecklistItem
// ─────────────────────────────────────────────────────────────────────────────
void ChecklistItem(CheckStatus status, std::string_view label, std::string_view detail) {
    const char* icon;
    ImVec4 color;
    switch (status) {
        case CheckStatus::Ok:      icon = "●"; color = kColorSuccess; break;
        case CheckStatus::Warning: icon = "◆"; color = kColorWarning; break;
        case CheckStatus::Failed:  icon = "✕"; color = kColorError;   break;
        case CheckStatus::Running: icon = "◌"; color = kColorInfo;    break;
        default:                   icon = "○"; color = kColorTextMuted; break;
    }

    ImGui::TextColored(color, "%s", icon);
    ImGui::SameLine(0, 8.0f);
    ImGui::TextUnformatted(label.data(), label.data() + label.size());

    if (!detail.empty()) {
        ImGui::SameLine();
        ImGui::TextColored(kColorTextMuted, "— %.*s", static_cast<int>(detail.size()), detail.data());
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// TextCentered
// ─────────────────────────────────────────────────────────────────────────────
void TextCentered(std::string_view text) {
    const float width = ImGui::GetContentRegionAvail().x;
    const float textW = ImGui::CalcTextSize(text.data()).x;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (width - textW) * 0.5f);
    ImGui::TextUnformatted(text.data(), text.data() + text.size());
}

} // namespace sht::ds
