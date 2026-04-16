#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// SetupWizardScreen
//
// Step-by-step guided setup view (AppState::GuidedSetup).
// ─────────────────────────────────────────────────────────────────────────────

#include "ui/SetupWizardPresenter.h"
#include "audio/DeviceManager.h"
#include <vector>

namespace sht::screens {

enum class WizardAction {
    None,
    Back,
    Next,
    Finish,
    Cancel,
    DeviceSelectionChanged,
};

struct WizardEvent {
    WizardAction action        = WizardAction::None;
    int          inputDevIdx   = -1;
    int          outputDevIdx  = -1;
};

WizardEvent RenderSetupWizard(const WizardViewModel&              vm,
                              const std::vector<AudioDeviceInfo>& inputDevices,
                              const std::vector<AudioDeviceInfo>& outputDevices,
                              int& selectedInputIdx,
                              int& selectedOutputIdx);

} // namespace sht::screens
