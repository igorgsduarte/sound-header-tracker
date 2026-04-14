#pragma once

#include "app/Config.h"
#include "app/ModeCapabilities.h"
#include "app/OperatingMode.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"
#include "ui/AppStateMachine.h"

#include <functional>
#include <string>
#include <vector>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// Individual step identifiers for the guided setup wizard.
// ─────────────────────────────────────────────────────────────────────────────
enum class WizardStep {
    Welcome,        // Overview of what the wizard will configure.
    AudioDevice,    // Select and validate input / output audio devices.
    VirtualDevice,  // Install / configure virtual audio cable (Games only).
    HeadTracker,    // Configure OpenTrack host/port and test connection (Games only).
    Assets,         // HRTF file selection — required for binaural rendering.
    Summary,        // Review + confirm before finishing.
};

[[nodiscard]] inline const char* toString(WizardStep s) noexcept {
    switch (s) {
        case WizardStep::Welcome:       return "welcome";
        case WizardStep::AudioDevice:   return "audio-device";
        case WizardStep::VirtualDevice: return "virtual-device";
        case WizardStep::HeadTracker:   return "head-tracker";
        case WizardStep::Assets:        return "assets";
        case WizardStep::Summary:       return "summary";
    }
    return "unknown";
}

// ─────────────────────────────────────────────────────────────────────────────
// View model for a single wizard step.
// ─────────────────────────────────────────────────────────────────────────────
struct WizardStepViewModel {
    WizardStep  step;
    std::string title;
    std::string description;
    std::vector<std::string> instructions;
    std::vector<std::string> links;         // Help / download URLs.
    bool        canSkip     = false;        // Optional steps may be skipped.
    bool        isComplete  = false;        // Set after the user confirms this step.
    bool        hasError    = false;
    std::string errorMessage;
};

// ─────────────────────────────────────────────────────────────────────────────
// Aggregated wizard state consumed by the GUI.
// ─────────────────────────────────────────────────────────────────────────────
struct WizardViewModel {
    OperatingMode mode;
    std::vector<WizardStepViewModel> steps;
    int  currentStepIndex = 0;
    bool canGoBack        = false;
    bool canGoForward     = false;
    bool canFinish        = false;

    [[nodiscard]] const WizardStepViewModel& currentStep() const {
        return steps[static_cast<std::size_t>(currentStepIndex)];
    }
    [[nodiscard]] WizardStepViewModel& currentStep() {
        return steps[static_cast<std::size_t>(currentStepIndex)];
    }
};

// Pending changes the wizard will apply to AppConfig when finished.
struct WizardConfigDelta {
    int         inputDevice     = -2;   // -2 = no change
    int         outputDevice    = -2;
    std::string trackerHost;
    int         trackerPort     = -1;
    std::string hrtfPath;
    bool        trackingEnabled = true;
};

// ─────────────────────────────────────────────────────────────────────────────
// SetupWizardPresenter
//
// Drives the guided setup wizard.  The GUI advances / reverses steps by
// calling next() / back().  Each step exposes a set of inputs; the presenter
// validates them and marks the step complete when they are acceptable.
// On finish() the presenter produces a WizardConfigDelta and sends
// SetupCompleted to the state machine.
// ─────────────────────────────────────────────────────────────────────────────
class SetupWizardPresenter {
public:
    using ViewModelChanged = std::function<void(const WizardViewModel&)>;

    SetupWizardPresenter(AppStateMachine&    stateMachine,
                         const AppConfig&    config,
                         const DeviceManager& deviceManager,
                         OperatingMode       mode);

    void onViewModelChanged(ViewModelChanged cb) { onChange_ = std::move(cb); }

    [[nodiscard]] const WizardViewModel& viewModel() const noexcept { return vm_; }

    // Navigation
    void next();
    void back();
    void cancel();   // Sends SetupCancelled → SafeMode.
    void finish();   // Sends SetupCompleted → re-validation.

    // ── Step-specific mutations ───────────────────────────────────────────

    // AudioDevice step
    void setInputDevice(int deviceIndex);
    void setOutputDevice(int deviceIndex);
    [[nodiscard]] ValidationReport validateDeviceSelection() const;

    // HeadTracker step
    void setTrackerHost(const std::string& host);
    void setTrackerPort(int port);

    // Assets step
    void setHrtfPath(const std::string& path);
    [[nodiscard]] bool validateHrtfPath() const;

    // Retrieve the pending config delta after finish().
    [[nodiscard]] const WizardConfigDelta& configDelta() const noexcept { return delta_; }

private:
    AppStateMachine&     sm_;
    const AppConfig&     config_;
    const DeviceManager& deviceMgr_;
    WizardViewModel      vm_;
    WizardConfigDelta    delta_;
    ViewModelChanged     onChange_;

    void buildSteps(OperatingMode mode);
    void refreshNavigation();
    void notify() { if (onChange_) onChange_(vm_); }
};

} // namespace sht
