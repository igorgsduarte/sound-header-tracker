#include "ui/screens/SplashScreen.h"
#include "ui/design/DesignSystem.h"
#include "ui/design/Widgets.h"

#include "imgui.h"

#include <cmath>

namespace sht::screens {

namespace {

ds::CheckStatus checkStatusFromValidation(ValidationStatus vs) {
    switch (vs) {
        case ValidationStatus::Passed:  return ds::CheckStatus::Ok;
        case ValidationStatus::Warning: return ds::CheckStatus::Warning;
        case ValidationStatus::Failed:  return ds::CheckStatus::Failed;
    }
    return ds::CheckStatus::Ok;
}

} // namespace

void RenderSplash(const SplashViewModel& vm,
                  const ValidationReport& /*report*/,
                  float                   progress,
                  bool&                   outExitRequested) {
    using namespace ds;

    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;

    ImGui::SetNextWindowPos({ 0, 0 });
    ImGui::SetNextWindowSize({ W, H });
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kColorBgBase);
    ImGui::Begin("##splash", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove       |
                 ImGuiWindowFlags_NoSavedSettings);

    // ── Centered content area ────────────────────────────────────────────────
    const float contentW  = 520.0f;
    const float contentX  = (W - contentW) * 0.5f;
    const float contentY  = H * 0.12f;
    ImGui::SetCursorPos({ contentX, contentY });

    ImGui::BeginGroup();

    // App name logotype
    ImGui::PushStyleColor(ImGuiCol_Text, kColorPurpleGlow);
    ImGui::SetWindowFontScale(2.4f);
    TextCentered("SHT");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();

    ImGui::Spacing();

    // Subtitle
    ImGui::PushStyleColor(ImGuiCol_Text, kColorTextSecondary);
    TextCentered("Sound Head Tracker");
    ImGui::PopStyleColor();

    ImGui::Spacing();
    ImGui::Spacing();

    // Version badge
    char verBuf[32];
    std::snprintf(verBuf, sizeof(verBuf), "v%s", vm.appVersion.c_str());
    ImGui::PushStyleColor(ImGuiCol_Text, kColorTextMuted);
    TextCentered(verBuf);
    ImGui::PopStyleColor();

    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::Spacing();

    // Status message
    ImGui::PushStyleColor(ImGuiCol_Text, kColorTextSecondary);
    ImGui::SetCursorPosX(contentX);
    ImGui::TextWrapped("%s", vm.statusMessage.c_str());
    ImGui::PopStyleColor();

    ImGui::Spacing();

    // Progress bar (full content width)
    ImGui::SetCursorPosX(contentX);
    ImGui::SetNextItemWidth(contentW);
    ProgressBar(progress, 5.0f);

    ImGui::Spacing();
    ImGui::Spacing();

    // Checklist
    if (!vm.checks.empty()) {
        ImGui::SetCursorPosX(contentX);
        if (BeginCard("Startup checks", { contentW, 0.0f })) {
            for (const auto& check : vm.checks) {
                const auto status = checkStatusFromValidation(check.status);
                ChecklistItem(status, check.label, check.detail);
            }
        }
        EndCard();
    }

    ImGui::EndGroup();

    // ── Bottom controls ──────────────────────────────────────────────────────
    ImGui::SetCursorPos({ contentX, H - 56.0f });
    ImGui::SetNextItemWidth(contentW);
    if (GhostButton("Exit")) {
        outExitRequested = true;
    }

    ImGui::End();
    ImGui::PopStyleColor();
}

} // namespace sht::screens
