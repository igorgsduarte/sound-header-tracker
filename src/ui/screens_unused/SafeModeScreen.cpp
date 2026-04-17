#include "ui/screens/SafeModeScreen.h"
#include "ui/design/DesignSystem.h"
#include "ui/design/Widgets.h"

#include "imgui.h"

#include <cstdio>

namespace sht::screens {

SafeModeAction RenderSafeMode(const std::string& reason,
                               const std::string& configPath) {
    using namespace ds;
    SafeModeAction action = SafeModeAction::None;

    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;

    ImGui::SetNextWindowPos({ 0, 0 });
    ImGui::SetNextWindowSize({ W, H });
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kColorBgBase);
    ImGui::Begin("##safemode", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove       |
                 ImGuiWindowFlags_NoSavedSettings);

    const float cardW = 480.0f;
    const float cardH = 240.0f;
    ImGui::SetCursorPos({ (W - cardW) * 0.5f, (H - cardH) * 0.5f });

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.25f, 0.05f, 0.05f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Border,  kColorError);
    if (ImGui::BeginChild("##safemode_card", { cardW, cardH },
                          ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_NoScrollbar)) {

        ImGui::PushStyleColor(ImGuiCol_Text, kColorError);
        TextCentered("\xE2\x9B\x94  Safe Mode");
        ImGui::PopStyleColor();

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextColored(kColorTextSecondary, "Reason:");
        ImGui::SameLine();
        ImGui::TextColored(kColorTextPrimary, "%s", reason.c_str());

        if (!configPath.empty()) {
            ImGui::Spacing();
            ImGui::TextColored(kColorTextMuted, "Config: %s", configPath.c_str());
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        const float btnTotalW = 210.0f;
        ImGui::SetCursorPosX((cardW - btnTotalW) * 0.5f);
        if (SecondaryButton("Retry")) action = SafeModeAction::Retry;
        ImGui::SameLine(0, kGapSmall);
        if (DangerButton("Exit")) action = SafeModeAction::Exit;
    }
    ImGui::EndChild();
    ImGui::PopStyleColor(2);

    ImGui::End();
    ImGui::PopStyleColor();

    return action;
}

} // namespace sht::screens
