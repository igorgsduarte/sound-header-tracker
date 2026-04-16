#include "ui/screens/AdvancedSettingsScreen.h"
#include "ui/design/DesignSystem.h"
#include "ui/design/Widgets.h"

#include "imgui.h"

#include <cstdio>
#include <cstring>
#include <array>

namespace sht::screens {

namespace {

constexpr float kTabContentHeight = 360.0f;
constexpr std::size_t kPathBufSize = 512;

void renderAudioRoutingTab(SettingsViewModel& vm,
                           const std::vector<AudioDeviceInfo>& inputDevices,
                           const std::vector<AudioDeviceInfo>& outputDevices) {
    using namespace ds;
    auto& ar = vm.audioRouting;

    ImGui::TextColored(kColorTextSecondary, "Input Device");
    ImGui::SetNextItemWidth(-1);
    const char* inputPreview = "Default";
    if (ar.inputDeviceIndex >= 0 && ar.inputDeviceIndex < static_cast<int>(inputDevices.size()))
        inputPreview = inputDevices[static_cast<std::size_t>(ar.inputDeviceIndex)].name.c_str();
    if (ImGui::BeginCombo("##s_input", inputPreview)) {
        for (int i = 0; i < static_cast<int>(inputDevices.size()); ++i) {
            ImGui::PushID(i);
            const bool sel = (i == ar.inputDeviceIndex);
            if (ImGui::Selectable(inputDevices[static_cast<std::size_t>(i)].name.c_str(), sel))
                ar.inputDeviceIndex = i;
            if (sel) ImGui::SetItemDefaultFocus();
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }

    ImGui::Spacing();
    ImGui::TextColored(kColorTextSecondary, "Output Device");
    ImGui::SetNextItemWidth(-1);
    const char* outputPreview = "Default";
    if (ar.outputDeviceIndex >= 0 && ar.outputDeviceIndex < static_cast<int>(outputDevices.size()))
        outputPreview = outputDevices[static_cast<std::size_t>(ar.outputDeviceIndex)].name.c_str();
    if (ImGui::BeginCombo("##s_output", outputPreview)) {
        for (int i = 0; i < static_cast<int>(outputDevices.size()); ++i) {
            ImGui::PushID(i);
            const bool sel = (i == ar.outputDeviceIndex);
            if (ImGui::Selectable(outputDevices[static_cast<std::size_t>(i)].name.c_str(), sel))
                ar.outputDeviceIndex = i;
            if (sel) ImGui::SetItemDefaultFocus();
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }

    ImGui::Spacing();

    // Sample rate
    ImGui::TextColored(kColorTextSecondary, "Sample Rate");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(120);
    const char* rates[] = { "44100", "48000", "88200", "96000" };
    int rateIdx = 1;
    if (ar.sampleRate == 44100.0) rateIdx = 0;
    else if (ar.sampleRate == 88200.0) rateIdx = 2;
    else if (ar.sampleRate == 96000.0) rateIdx = 3;
    if (ImGui::Combo("##srate", &rateIdx, rates, 4)) {
        const double values[] = { 44100.0, 48000.0, 88200.0, 96000.0 };
        ar.sampleRate = values[rateIdx];
        vm.isDirty = true;
    }

    ImGui::Spacing();

    // Buffer size
    ImGui::TextColored(kColorTextSecondary, "Buffer Size");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(120);
    const char* bufSizes[] = { "64", "128", "256", "512" };
    int bufIdx = 0;
    if (ar.bufferSize == 128) bufIdx = 1;
    else if (ar.bufferSize == 256) bufIdx = 2;
    else if (ar.bufferSize == 512) bufIdx = 3;
    if (ImGui::Combo("##bufsz", &bufIdx, bufSizes, 4)) {
        const int values[] = { 64, 128, 256, 512 };
        ar.bufferSize = values[bufIdx];
        vm.isDirty = true;
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Smaller buffers = lower latency, higher CPU load");

    ImGui::Spacing();

    // Validation summary
    if (!ar.isValid) {
        ImGui::PushStyleColor(ImGuiCol_Text, kColorError);
        ImGui::TextWrapped("⚠  %s", ar.validationSummary.c_str());
        ImGui::PopStyleColor();
    }
}

void renderTrackingTab(SettingsViewModel& vm, TrackingConfigViewModel& tvr,
                       SettingsAction& outAction) {
    using namespace ds;
    auto& t = vm.tracking;

    ToggleSwitch("Enable Tracking", t.enabled);

    ImGui::Spacing();
    SectionHeader("Connection");

    static char hostBuf[128];
    if (hostBuf[0] == '\0') std::strncpy(hostBuf, t.host.c_str(), sizeof(hostBuf));
    if (LabeledInputText("Host", hostBuf, sizeof(hostBuf))) {
        t.host = hostBuf;
        vm.isDirty = true;
    }

    ImGui::TextColored(kColorTextSecondary, "Port");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80);
    if (ImGui::InputInt("##port", &t.port, 0)) {
        vm.isDirty = true;
    }

    ImGui::Spacing();

    // Status
    ImGui::TextColored(kColorTextSecondary, "Status:");
    ImGui::SameLine();
    StatusLed(tvr.isConnected, tvr.statusMessage);
    ImGui::SameLine();
    ImGui::TextColored(tvr.isConnected ? kColorSuccess : kColorTextMuted,
                       "%s", tvr.statusMessage.c_str());

    ImGui::Spacing();
    if (SecondaryButton("Test Connection")) {
        outAction = SettingsAction::TestConnection;
    }

    ImGui::Spacing();
    SectionHeader("Sensitivity & Smoothing");

    LabeledSliderFloat("Sensitivity", tvr.sensitivityScale, 0.1f, 3.0f, "%.2fx",
                       "Multiplier applied to yaw/pitch/roll before rendering.");
    LabeledSliderFloat("Smoothing",   tvr.smoothingFactor,  0.0f, 1.0f, "%.2f",
                       "0 = no smoothing, 1 = maximum smoothing.");
}

void renderHrtfTab(SettingsViewModel& vm, SettingsAction& outAction) {
    using namespace ds;
    auto& ar = vm.audioRouting;

    ImGui::TextColored(kColorTextSecondary, "HRTF File Path");
    ImGui::Spacing();

    static char hrtfBuf[kPathBufSize];
    if (hrtfBuf[0] == '\0' && !ar.hrtfPath.empty())
        std::strncpy(hrtfBuf, ar.hrtfPath.c_str(), sizeof(hrtfBuf));

    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 100.0f);
    if (ImGui::InputText("##hrtf_path", hrtfBuf, sizeof(hrtfBuf))) {
        ar.hrtfPath = hrtfBuf;
        vm.isDirty  = true;
    }
    ImGui::SameLine();
    if (SecondaryButton("Browse")) {
        outAction = SettingsAction::BrowseHrtf;
    }

    ImGui::Spacing();
    ImGui::TextColored(kColorTextMuted,
        "Supported formats: CIPIC CSV (.csv), SOFA (.sofa)\n"
        "Leave empty to use the built-in synthetic HRTF.");

    if (ar.hrtfPath.empty()) {
        ImGui::Spacing();
        StatusChip("Using synthetic HRTF fallback", ChipVariant::Warning);
    }
}

void renderGamesTab(SettingsViewModel& vm) {
    using namespace ds;
    auto& g = vm.games;

    ToggleSwitch("Run preflight before session", g.runPreflightOnStart);
    ToggleSwitch("Require virtual audio device",  g.virtualDeviceRequired);

    ImGui::Spacing();
    SectionHeader("Default Preset");

    static char presetBuf[128];
    if (presetBuf[0] == '\0' && !g.defaultPresetId.empty())
        std::strncpy(presetBuf, g.defaultPresetId.c_str(), sizeof(presetBuf));

    LabeledInputText("Preset ID", presetBuf, sizeof(presetBuf));
}

} // namespace

SettingsAction RenderAdvancedSettings(SettingsViewModel&                vm,
                                      TrackingConfigViewModel&           trackVm,
                                      const std::vector<AudioDeviceInfo>& inputDevices,
                                      const std::vector<AudioDeviceInfo>& outputDevices) {
    using namespace ds;
    SettingsAction action = SettingsAction::None;

    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;
    const float contentY = kNavBarHeight + kMargin;
    const float panelH   = H - contentY - kMargin;
    const float panelW   = W - kMargin * 2.0f;

    ImGui::SetNextWindowPos({ 0, contentY });
    ImGui::SetNextWindowSize({ W, panelH });
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kColorBgBase);
    ImGui::Begin("##settings", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove       |
                 ImGuiWindowFlags_NoSavedSettings);

    if (BeginCard("Advanced Settings", { panelW, panelH - kMargin * 2.0f })) {
        // Tab bar
        if (ImGui::BeginTabBar("##settings_tabs")) {
            if (ImGui::BeginTabItem("Audio Routing")) {
                renderAudioRoutingTab(vm, inputDevices, outputDevices);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Tracking")) {
                renderTrackingTab(vm, trackVm, action);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("HRTF")) {
                renderHrtfTab(vm, action);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Games")) {
                renderGamesTab(vm);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // Save / Discard / Close row
        if (PrimaryButton("Save", vm.isDirty))
            action = SettingsAction::Save;
        ImGui::SameLine(0, kGapSmall);
        if (SecondaryButton("Discard", vm.isDirty))
            action = SettingsAction::Discard;
        ImGui::SameLine(0, kGapSmall);
        if (GhostButton("Close"))
            action = SettingsAction::Close;
    }
    EndCard();

    ImGui::End();
    ImGui::PopStyleColor();

    return action;
}

} // namespace sht::screens
