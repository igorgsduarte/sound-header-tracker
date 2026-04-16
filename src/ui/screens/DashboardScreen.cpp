#include "ui/screens/DashboardScreen.h"
#include "ui/design/DesignSystem.h"
#include "ui/design/Widgets.h"
#include "ui/design/RadarComponent.h"

#include "imgui.h"

#include <cstdio>

namespace sht::screens {

DashboardEvent RenderDashboard(const DashboardViewModel&            vm,
                               const std::vector<AudioDeviceInfo>&  inputDevices,
                               const std::vector<AudioDeviceInfo>&  outputDevices,
                               int& selectedInputIdx,
                               int& selectedOutputIdx) {
    using namespace ds;

    DashboardEvent evt;
    const ImGuiIO& io = ImGui::GetIO();
    const float W     = io.DisplaySize.x;
    const float H     = io.DisplaySize.y;

    // Content area below the nav bar and above the status bar
    const float contentY = kNavBarHeight + kMargin;
    const float contentH = H - contentY - kStatusBarHeight - kMargin;

    ImGui::SetNextWindowPos({ 0, contentY });
    ImGui::SetNextWindowSize({ W, contentH });
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kColorBgBase);
    ImGui::Begin("##dashboard", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove       |
                 ImGuiWindowFlags_NoSavedSettings);

    const float colGap   = kGapMedium;
    const float leftW    = 300.0f;
    const float rightW   = W - leftW - colGap - kMargin * 2.0f;

    // ── LEFT COLUMN: Audio Configuration ────────────────────────────────────
    ImGui::SetCursorPos({ kMargin, kMargin });
    if (BeginCard("Audio Configuration", { leftW, contentH - kMargin * 2.0f })) {

        // Input device
        ImGui::TextColored(kColorTextSecondary, "Input device");
        ImGui::SetNextItemWidth(-1);

        // Build label for current selection
        const char* inputPreview = (selectedInputIdx >= 0 &&
                                    selectedInputIdx < static_cast<int>(inputDevices.size()))
            ? inputDevices[static_cast<std::size_t>(selectedInputIdx)].name.c_str()
            : "Default";

        if (ImGui::BeginCombo("##input_dev", inputPreview)) {
            for (int i = 0; i < static_cast<int>(inputDevices.size()); ++i) {
                const bool sel = (i == selectedInputIdx);
                if (ImGui::Selectable(inputDevices[static_cast<std::size_t>(i)].name.c_str(), sel)) {
                    selectedInputIdx = i;
                }
                if (sel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        // Input channels badge
        {
            char ch[32];
            std::snprintf(ch, sizeof(ch), "%d ch", vm.devices.inputChannels);
            ImGui::SameLine();
            ImGui::TextColored(kColorTextMuted, "%s", ch);
        }

        ImGui::Spacing();

        // Output device
        ImGui::TextColored(kColorTextSecondary, "Output device");
        ImGui::SetNextItemWidth(-1);

        const char* outputPreview = (selectedOutputIdx >= 0 &&
                                     selectedOutputIdx < static_cast<int>(outputDevices.size()))
            ? outputDevices[static_cast<std::size_t>(selectedOutputIdx)].name.c_str()
            : "Default";

        if (ImGui::BeginCombo("##output_dev", outputPreview)) {
            for (int i = 0; i < static_cast<int>(outputDevices.size()); ++i) {
                const bool sel = (i == selectedOutputIdx);
                if (ImGui::Selectable(outputDevices[static_cast<std::size_t>(i)].name.c_str(), sel)) {
                    selectedOutputIdx = i;
                }
                if (sel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // Presets row
        ImGui::TextColored(kColorTextSecondary, "Preset");
        ImGui::SetNextItemWidth(-1);
        const char* presetLabel = vm.activePresetId.empty() ? "None" : vm.activePresetId.c_str();
        if (ImGui::BeginCombo("##preset", presetLabel)) {
            int pi = 0;
            for (const auto& preset : vm.availablePresets) {
                ImGui::PushID(pi++);
                const bool sel = (preset.id == vm.activePresetId);
                if (ImGui::Selectable(preset.name.c_str(), sel)) {
                    evt.action  = DashboardAction::SwitchPreset;
                    evt.payload = preset.id;
                }
                if (sel) ImGui::SetItemDefaultFocus();
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // Start / Stop button
        const bool canStart = vm.canEnableProcessing;
        if (vm.processingEnabled) {
            if (DangerButton("Stop Audio Processing")) {
                evt.action = DashboardAction::StopAudio;
            }
        } else {
            if (PrimaryButton("Start Audio Processing", canStart)) {
                evt.action = DashboardAction::StartAudio;
            }
        }

        ImGui::Spacing();

        if (SecondaryButton("Run Validation")) {
            evt.action = DashboardAction::RunValidation;
        }

        ImGui::Spacing();

        if (GhostButton("Guided Setup...")) {
            evt.action = DashboardAction::OpenGuidedSetup;
        }
    }
    EndCard();

    // ── RIGHT COLUMN: Radar + Tracker ────────────────────────────────────────
    ImGui::SetCursorPos({ kMargin + leftW + colGap, kMargin });
    if (BeginCard("Spatial Radar", { rightW, contentH - kMargin * 2.0f })) {

        // Radar
        const float radarSize = rightW - kCardPadding * 2.0f - 20.0f;
        const float clampedSize = radarSize > 240.0f ? 240.0f : radarSize;
        const float radarX = (rightW - clampedSize) * 0.5f;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + radarX);
        DrawSpatialRadar(vm.spatialRadar, clampedSize);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // Tracker status
        ImGui::TextColored(kColorTextSecondary, "Head Tracker");
        ImGui::SameLine();
        StatusLed(vm.tracker.active, vm.tracker.active ? "Tracker connected" : "Tracker offline");
        ImGui::SameLine();
        if (vm.tracker.active) {
            char lastPkt[48];
            std::snprintf(lastPkt, sizeof(lastPkt), "%.0f ms ago", vm.tracker.lastPacketAgo * 1000.0);
            ImGui::TextColored(kColorTextMuted, "%s:%d — %s",
                               vm.tracker.host.c_str(), vm.tracker.port, lastPkt);
        } else {
            ImGui::TextColored(kColorTextMuted, "No signal — %s:%d",
                               vm.tracker.host.c_str(), vm.tracker.port);
        }

        ImGui::Spacing();

        // Orientation readout
        if (vm.tracker.active) {
            const auto& ori = vm.spatialRadar.headOrientation;
            char buf[64];
            std::snprintf(buf, sizeof(buf),
                          "Y: %+.1f°  P: %+.1f°  R: %+.1f°",
                          static_cast<double>(ori.yaw),
                          static_cast<double>(ori.pitch),
                          static_cast<double>(ori.roll));
            ImGui::TextColored(kColorPurpleGlow, "%s", buf);
        }

        // Health warnings (compact)
        if (vm.healthReport.hasBlockingIssues()) {
            ImGui::Spacing();
            ImGui::TextColored(kColorWarning, "⚠  Validation issues present");
        }
    }
    EndCard();

    ImGui::End();
    ImGui::PopStyleColor();

    // ── STATUS BAR ────────────────────────────────────────────────────────────
    ImGui::SetNextWindowPos({ 0, H - kStatusBarHeight });
    ImGui::SetNextWindowSize({ W, kStatusBarHeight });
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kColorBgSurface);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { 12.0f, 4.0f });
    ImGui::Begin("##statusbar", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove       |
                 ImGuiWindowFlags_NoSavedSettings);

    // Mode chip
    const bool isGames = (vm.mode == OperatingMode::Games);
    ImGui::PushStyleColor(ImGuiCol_Text, isGames ? kColorPurpleGlow : kColorInfo);
    ImGui::TextUnformatted(isGames ? "🎮 Games" : "🎵 Music");
    ImGui::PopStyleColor();

    ImGui::SameLine(0, 20.0f);

    // Pipeline LED
    StatusLed(vm.processingEnabled, vm.processingEnabled ? "Audio running" : "Audio stopped");
    ImGui::SameLine(0, 6.0f);
    ImGui::TextColored(vm.processingEnabled ? kColorSuccess : kColorTextMuted,
                       vm.processingEnabled ? "Running" : "Stopped");

    ImGui::SameLine();

    // Profile
    ImGui::TextColored(kColorTextMuted, "|");
    ImGui::SameLine(0, 8.0f);
    ImGui::TextColored(kColorTextSecondary, "Profile: %s", vm.activeProfileName.c_str());

    // Safe mode badge
    if (vm.isSafeMode) {
        ImGui::SameLine();
        ImGui::TextColored(kColorError, "[ SAFE MODE ]");
    }

    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    return evt;
}

} // namespace sht::screens
