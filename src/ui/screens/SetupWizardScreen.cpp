#include "ui/screens/SetupWizardScreen.h"
#include "ui/design/DesignSystem.h"
#include "ui/design/Widgets.h"

#include "imgui.h"

#include <cstdio>

namespace sht::screens {

namespace {

void renderStepIndicator(const WizardViewModel& vm) {
    using namespace ds;

    const int  nSteps     = static_cast<int>(vm.steps.size());
    if (nSteps == 0) return;

    const float dotR       = 10.0f;
    const float dotSpacing = 80.0f;
    const float totalW     = dotSpacing * (nSteps - 1) + dotR * 2.0f;
    const ImGuiIO& io      = ImGui::GetIO();
    const float startX     = (io.DisplaySize.x - totalW) * 0.5f;
    const float y          = ImGui::GetCursorScreenPos().y + dotR + 4.0f;

    ImDrawList* dl = ImGui::GetWindowDrawList();

    for (int i = 0; i < nSteps; ++i) {
        const float cx = startX + dotR + static_cast<float>(i) * dotSpacing;

        // Connector line — filled up to (and including) the current step
        if (i > 0) {
            const float prevCx  = cx - dotSpacing;
            const ImU32 lineCol = (i <= vm.currentStepIndex) ? kU32PurplePrimary : kU32Border;
            dl->AddLine({ prevCx + dotR, y }, { cx - dotR, y }, lineCol, 2.0f);
        }

        // A dot is "done" only if the user has already passed through it
        const bool done   = (i < vm.currentStepIndex);
        const bool active = (i == vm.currentStepIndex);
        const ImU32 fillCol = (done || active) ? kU32PurplePrimary : kU32BgSurface;
        const ImU32 ringCol = (done || active) ? kU32PurplePrimary : kU32Border;
        dl->AddCircleFilled({ cx, y }, dotR, fillCol);
        dl->AddCircle({ cx, y }, dotR, ringCol, 0, 2.0f);

        if (!done) {
            char lbl[4];
            std::snprintf(lbl, sizeof(lbl), "%d", i + 1);
            dl->AddText({ cx - 4.0f, y - 7.0f }, active ? IM_COL32_WHITE : kU32TextMuted, lbl);
        }
        // Completed steps: filled circle with no number (acts as a visual check)
    }

    ImGui::Dummy({ 0, dotR * 2.0f + 12.0f });
}

void renderStepContent(const WizardStepViewModel& step,
                       OperatingMode               mode,
                       const std::vector<AudioDeviceInfo>& inputDevices,
                       const std::vector<AudioDeviceInfo>& outputDevices,
                       int& selectedInputIdx,
                       int& selectedOutputIdx,
                       WizardEvent& outEvt) {
    using namespace ds;

    // Show error if present
    if (step.hasError) {
        ImGui::PushStyleColor(ImGuiCol_Text, kColorError);
        ImGui::TextWrapped("\xE2\x9A\xA0  %s", step.errorMessage.c_str());
        ImGui::PopStyleColor();
        ImGui::Spacing();
    }

    ImGui::TextColored(kColorTextSecondary, "%s", step.description.c_str());
    ImGui::Spacing();

    // Instructions
    for (const auto& instr : step.instructions) {
        ImGui::Bullet();
        ImGui::TextColored(kColorTextPrimary, "%s", instr.c_str());
    }

    // AudioDevice step: show device dropdowns
    if (step.step == WizardStep::AudioDevice) {
        ImGui::Spacing();
        SectionHeader("Select Devices");

        const char* inputLabel  = (mode == OperatingMode::Games)
            ? "Virtual Audio Source" : "Audio Source";
        const char* outputLabel = "Headphones / Speakers";

        ImGui::TextColored(kColorTextSecondary, "%s", inputLabel);
        ImGui::SetNextItemWidth(-1);
        const char* inPrev = (selectedInputIdx >= 0 &&
                              selectedInputIdx < static_cast<int>(inputDevices.size()))
            ? inputDevices[static_cast<std::size_t>(selectedInputIdx)].name.c_str()
            : "-- Select --";
        if (ImGui::BeginCombo("##wz_input", inPrev)) {
            for (int i = 0; i < static_cast<int>(inputDevices.size()); ++i) {
                ImGui::PushID(i);
                bool sel = (i == selectedInputIdx);
                if (ImGui::Selectable(inputDevices[static_cast<std::size_t>(i)].name.c_str(), sel)) {
                    selectedInputIdx = i;
                    outEvt.action        = WizardAction::DeviceSelectionChanged;
                    outEvt.inputDevIdx   = inputDevices[static_cast<std::size_t>(i)].index;
                    outEvt.outputDevIdx  = (selectedOutputIdx >= 0 && selectedOutputIdx < static_cast<int>(outputDevices.size()))
                        ? outputDevices[static_cast<std::size_t>(selectedOutputIdx)].index : -1;
                }
                if (sel) ImGui::SetItemDefaultFocus();
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }

        ImGui::Spacing();
        ImGui::TextColored(kColorTextSecondary, "%s", outputLabel);
        ImGui::SetNextItemWidth(-1);
        const char* outPrev = (selectedOutputIdx >= 0 &&
                               selectedOutputIdx < static_cast<int>(outputDevices.size()))
            ? outputDevices[static_cast<std::size_t>(selectedOutputIdx)].name.c_str()
            : "-- Select --";
        if (ImGui::BeginCombo("##wz_output", outPrev)) {
            for (int i = 0; i < static_cast<int>(outputDevices.size()); ++i) {
                ImGui::PushID(i);
                bool sel = (i == selectedOutputIdx);
                if (ImGui::Selectable(outputDevices[static_cast<std::size_t>(i)].name.c_str(), sel)) {
                    selectedOutputIdx = i;
                    outEvt.action        = WizardAction::DeviceSelectionChanged;
                    outEvt.inputDevIdx   = (selectedInputIdx >= 0 && selectedInputIdx < static_cast<int>(inputDevices.size()))
                        ? inputDevices[static_cast<std::size_t>(selectedInputIdx)].index : -1;
                    outEvt.outputDevIdx  = outputDevices[static_cast<std::size_t>(i)].index;
                }
                if (sel) ImGui::SetItemDefaultFocus();
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
    }
}

} // namespace

WizardEvent RenderSetupWizard(const WizardViewModel&              vm,
                               const std::vector<AudioDeviceInfo>& inputDevices,
                               const std::vector<AudioDeviceInfo>& outputDevices,
                               int& selectedInputIdx,
                               int& selectedOutputIdx) {
    using namespace ds;
    WizardEvent evt;

    if (vm.steps.empty()) return evt;

    const ImGuiIO& io = ImGui::GetIO();
    const float W = io.DisplaySize.x;
    const float H = io.DisplaySize.y;

    constexpr float kPadX    = 48.0f;
    constexpr float kPadY    = 32.0f;
    constexpr float kNavBarH = 56.0f;

    ImGui::SetNextWindowPos({ 0, 0 });
    ImGui::SetNextWindowSize({ W, H });
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kColorBgBase);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, { kPadX, kPadY });
    ImGui::Begin("##wizard", nullptr,
                 ImGuiWindowFlags_NoDecoration |
                 ImGuiWindowFlags_NoMove       |
                 ImGuiWindowFlags_NoSavedSettings);

    // Step indicator
    renderStepIndicator(vm);
    ImGui::Separator();
    ImGui::Spacing();

    // Title
    const auto& step = vm.currentStep();
    ImGui::PushStyleColor(ImGuiCol_Text, kColorPurpleGlow);
    ImGui::TextUnformatted(step.title.c_str());
    ImGui::PopStyleColor();
    ImGui::Spacing();

    // Content area — fills all space above the nav bar
    const float usedY    = ImGui::GetCursorPosY();
    const float contentH = H - usedY - kNavBarH - kPadY;
    ImGui::BeginChild("##wz_content", { -1, contentH });
    renderStepContent(step, vm.mode, inputDevices, outputDevices,
                      selectedInputIdx, selectedOutputIdx, evt);
    ImGui::EndChild();

    ImGui::Separator();
    ImGui::Spacing();

    // Navigation row — right-aligned buttons with explicit widths
    constexpr float kBtnW_Cancel = 74.0f;
    constexpr float kBtnW_Back   = 90.0f;
    constexpr float kBtnW_Next   = 100.0f;
    constexpr float kGap         = 6.0f;
    const float totalBtnW = kBtnW_Cancel + kGap + kBtnW_Back + kGap + kBtnW_Next;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX()
        + ImGui::GetContentRegionAvail().x - totalBtnW);

    if (GhostButton("Cancel", true, kBtnW_Cancel))
        evt.action = WizardAction::Cancel;
    ImGui::SameLine(0, kGap);
    if (SecondaryButton("Back", vm.canGoBack, kBtnW_Back))
        evt.action = WizardAction::Back;
    ImGui::SameLine(0, kGap);
    if (vm.canFinish) {
        if (PrimaryButton("Finish", true, kBtnW_Next))
            evt.action = WizardAction::Finish;
    } else {
        if (PrimaryButton("Next", vm.canGoForward, kBtnW_Next))
            evt.action = WizardAction::Next;
    }

    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    return evt;
}

} // namespace sht::screens
