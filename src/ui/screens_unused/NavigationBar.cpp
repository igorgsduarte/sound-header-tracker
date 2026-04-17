#include "ui/screens/NavigationBar.h"
#include "ui/design/DesignSystem.h"
#include "ui/design/Widgets.h"

#include "imgui.h"

#include <cstring>

namespace sht::screens {

NavBarEvent RenderNavigationBar(NavTab        currentTab,
                                OperatingMode currentMode,
                                std::string_view version) {
    using namespace ds;
    NavBarEvent evt;

    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;

    ImGui::SetNextWindowPos({ 0, 0 });
    ImGui::SetNextWindowSize({ W, kNavBarHeight });
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kColorBgSurface);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(kMargin, 0));
    ImGui::Begin("##navbar", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove       |
                 ImGuiWindowFlags_NoSavedSettings |
                 ImGuiWindowFlags_NoScrollbar);

    // Logo wordmark
    ImGui::SetCursorPosY((kNavBarHeight - ImGui::GetTextLineHeight()) * 0.5f);
    ImGui::PushStyleColor(ImGuiCol_Text, kColorPurpleGlow);
    ImGui::Text("SHT");
    ImGui::PopStyleColor();
    ImGui::SameLine(0, kGapLarge);

    // Tab buttons
    struct TabEntry { const char* label; NavTab tab; };
    const TabEntry tabs[] = {
        { "Dashboard",   NavTab::Dashboard   },
        { "Settings",    NavTab::Settings    },
        { "Diagnostics", NavTab::Diagnostics },
    };

    ImGui::SetCursorPosY((kNavBarHeight - ImGui::GetFrameHeight()) * 0.5f);
    for (const auto& t : tabs) {
        const bool active = (t.tab == currentTab);
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button,        kColorPurplePrimary);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kColorPurpleHover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  kColorPurpleActive);
            ImGui::PushStyleColor(ImGuiCol_Text,          kColorTextPrimary);
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button,        ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kColorBgElevated);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive,  kColorBgElevated);
            ImGui::PushStyleColor(ImGuiCol_Text,          kColorTextSecondary);
        }
        if (ImGui::Button(t.label, { 110.0f, kNavBarHeight - 12.0f })) {
            evt.tabChanged   = true;
            evt.selectedTab  = t.tab;
        }
        ImGui::PopStyleColor(4);
        ImGui::SameLine(0, 4.0f);
    }

    // Right side: mode toggle + version
    const float rightItemsW = 160.0f;
    ImGui::SetCursorPosX(W - rightItemsW - kMargin);
    ImGui::SetCursorPosY((kNavBarHeight - ImGui::GetFrameHeight()) * 0.5f);

    const bool isGames = (currentMode == OperatingMode::Games);
    const char* modeLabel = isGames ? "GAMES" : "MUSIC";
    if (isGames) {
        ImGui::PushStyleColor(ImGuiCol_Button,        kColorPurplePrimary);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kColorPurpleHover);
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button,        kColorBgElevated);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kColorBgSurface);
    }
    if (ImGui::Button(modeLabel, { 60.0f, 22.0f })) {
        evt.modeChanged = true;
        evt.mode = isGames ? OperatingMode::Music : OperatingMode::Games;
    }
    ImGui::PopStyleColor(2);

    ImGui::SameLine(0, kGapSmall);
    ImGui::SetCursorPosY((kNavBarHeight - ImGui::GetTextLineHeight()) * 0.5f);
    // Create null-terminated version string from string_view
    char verBuf[32];
    const auto verLen = std::min(version.size(), sizeof(verBuf) - 1);
    std::memcpy(verBuf, version.data(), verLen);
    verBuf[verLen] = '\0';
    ImGui::TextColored(kColorTextMuted, "%s", verBuf);

    // Bottom separator line
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddLine({ 0, kNavBarHeight - 1 }, { W, kNavBarHeight - 1 }, kU32Border, 1.0f);

    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    return evt;
}

} // namespace sht::screens
