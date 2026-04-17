#include "ui/SetupWizardPresenter.h"

#include "app/DependencyValidator.h"
#include "audio/DeviceManager.h"

#include <filesystem>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// Step definitions
// ─────────────────────────────────────────────────────────────────────────────

static WizardStepViewModel makeWelcomeStep(OperatingMode mode) {
    WizardStepViewModel s;
    s.step  = WizardStep::Welcome;
    s.title = "Welcome to SHT";
    s.description =
        mode == OperatingMode::Games
            ? "This wizard will help you configure head tracking, audio routing "
              "and binaural rendering for sim-racing and other games."
            : "This wizard will help you configure your audio devices for "
              "immersive binaural listening.";
    s.instructions = {
        "Make sure your headphones are connected.",
        mode == OperatingMode::Games
            ? "Ensure OpenTrack is installed and your head-tracker hardware is ready."
            : "No additional hardware is required for Music mode.",
        "Click Next to begin.",
    };
    s.canSkip    = false;
    s.isComplete = true;   // Welcome is always complete.
    return s;
}

static WizardStepViewModel makeAudioDeviceStep(OperatingMode mode) {
    WizardStepViewModel s;
    s.step  = WizardStep::AudioDevice;

    if (mode == OperatingMode::Games) {
        s.title = "Audio Routing Setup";
        s.description =
            "SHT captures the simulator's 7.1 surround output through the bundled "
            "SHT Virtual Audio driver (or any compatible virtual audio cable). "
            "Route your simulator's audio output to 'SHT Virtual Input', then "
            "select it below as the Virtual Audio Source.";
        s.instructions = {
            "The SHT Virtual Audio driver should be installed automatically — "
            "look for 'SHT Virtual Input' in the device list below.",
            "In your simulator, set the audio output to 'SHT Virtual Input'.",
            "Select 'SHT Virtual Input' as the Virtual Audio Source below.",
            "Select your headphones or speakers as the output.",
        };
    } else {
        s.title = "Audio Source Setup";
        s.description =
            "Select the audio source SHT will process and the output device "
            "(your headphones or speakers) where binaural audio will be rendered.";
        s.instructions = {
            "Choose any stereo (or multichannel) audio source as the input.",
            "Select the headphones or speakers you want to listen on as the output.",
            "Both devices should share the same sample rate (48 kHz recommended).",
        };
    }

    s.canSkip    = false;
    s.isComplete = false;
    return s;
}

static WizardStepViewModel makeVirtualDeviceStep() {
    WizardStepViewModel s;
    s.step  = WizardStep::VirtualDevice;
    s.title = "Virtual Audio Device";
    s.description =
        "Games mode captures the game's 7.1 surround output through a virtual audio "
        "device, then renders it as binaural stereo on your headphones.  "
        "The SHT Virtual Audio driver is the recommended option — it is installed "
        "automatically by the SHT installer with no extra steps.";
    s.instructions = {
        "Preferred: the SHT Virtual Audio driver is bundled with SHT.  "
        "If it is not detected, re-run the SHT installer as Administrator.",
        "Alternative: install VB-Audio Virtual Cable or BlackHole 16ch, "
        "then set the game's audio output to that device.",
        "In your game, set the audio output device to 'SHT Virtual Input' "
        "(or your chosen virtual cable).",
        "Select that same device as the Virtual Audio Source in the previous step.",
    };
    s.links = {
        "https://github.com/igorgsduarte/sound-header-tracker",   // SHT releases page
        "https://vb-audio.com/Cable/",
    };
    s.canSkip    = false;
    s.isComplete = false;
    return s;
}

static WizardStepViewModel makeHeadTrackerStep(const AppConfig& config) {
    WizardStepViewModel s;
    s.step  = WizardStep::HeadTracker;
    s.title = "Head Tracker (OpenTrack)";
    s.description =
        "SHT receives head-orientation data from OpenTrack over "
        "UDP.  Configure the same host and port in OpenTrack's output settings.";
    s.instructions = {
        "Open OpenTrack → Output → Select 'UDP over network'.",
        "Set the destination address to 127.0.0.1 and port 4242 "
        "(or use the values below if you customised them).",
        "Click 'Start' in OpenTrack and then 'Test Connection' here.",
    };
    s.links = {
        "https://github.com/opentrack/opentrack",
    };
    s.canSkip    = true;    // Tracker is optional; the engine can still run.
    s.isComplete = false;
    return s;
}

static WizardStepViewModel makeAssetsStep(const AppConfig& config) {
    WizardStepViewModel s;
    s.step  = WizardStep::Assets;
    s.title = "HRTF File (Binaural Rendering)";
    s.description =
        "SHT uses a Head-Related Transfer Function (HRTF) to "
        "create the spatial audio effect.  Select a SOFA file or use the "
        "built-in default.";
    s.instructions = {
        "If you have a personalised HRTF (SOFA format), browse to it below.",
        "Leave the field empty to use the built-in generic HRTF.",
    };
    s.links = {
        "https://sofacoustics.org/data/database/",
    };
    s.canSkip    = true;
    s.isComplete = config.engine.hrtfPath.empty();   // Empty = use default = OK.
    return s;
}

static WizardStepViewModel makeSummaryStep() {
    WizardStepViewModel s;
    s.step  = WizardStep::Summary;
    s.title = "Review & Confirm";
    s.description =
        "Review your settings below.  Click Finish to apply them and start the "
        "validation process, or go Back to make corrections.";
    s.canSkip    = false;
    s.isComplete = true;
    return s;
}

// ─────────────────────────────────────────────────────────────────────────────

SetupWizardPresenter::SetupWizardPresenter(AppStateMachine&     stateMachine,
                                           const AppConfig&     config,
                                           const DeviceManager& deviceManager,
                                           OperatingMode        mode)
    : sm_(stateMachine)
    , config_(config)
    , deviceMgr_(deviceManager)
{
    buildSteps(mode);
    // Initialise delta from current config.
    delta_.inputDevice     = config.engine.inputDevice;
    delta_.outputDevice    = config.engine.outputDevice;
    delta_.trackerHost     = config.engine.trackerHost;
    delta_.trackerPort     = config.engine.trackerPort;
    delta_.hrtfPath        = config.engine.hrtfPath;
    delta_.trackingEnabled = (mode == OperatingMode::Games);
    refreshNavigation();
}

void SetupWizardPresenter::buildSteps(OperatingMode mode) {
    vm_.mode = mode;
    vm_.steps.clear();
    vm_.steps.push_back(makeWelcomeStep(mode));
    vm_.steps.push_back(makeAudioDeviceStep(mode));
    if (mode == OperatingMode::Games) {
        vm_.steps.push_back(makeVirtualDeviceStep());
        vm_.steps.push_back(makeHeadTrackerStep(config_));
    }
    vm_.steps.push_back(makeAssetsStep(config_));
    vm_.steps.push_back(makeSummaryStep());
    vm_.currentStepIndex = 0;
}

void SetupWizardPresenter::refreshNavigation() {
    const int last = static_cast<int>(vm_.steps.size()) - 1;
    vm_.canGoBack    = vm_.currentStepIndex > 0;
    vm_.canGoForward = vm_.currentStepIndex < last &&
                       (vm_.currentStep().isComplete || vm_.currentStep().canSkip);
    vm_.canFinish    = vm_.currentStepIndex == last;
}

void SetupWizardPresenter::next() {
    const int last = static_cast<int>(vm_.steps.size()) - 1;
    if (vm_.currentStepIndex < last) {
        ++vm_.currentStepIndex;
        refreshNavigation();
        notify();
    }
}

void SetupWizardPresenter::back() {
    if (vm_.currentStepIndex > 0) {
        --vm_.currentStepIndex;
        refreshNavigation();
        notify();
    }
}

void SetupWizardPresenter::cancel() {
    sm_.send(AppEvent::SetupCancelled);
}

void SetupWizardPresenter::finish() {
    sm_.send(AppEvent::SetupCompleted);
}

// ── AudioDevice step ──────────────────────────────────────────────────────────

void SetupWizardPresenter::setInputDevice(int index) {
    delta_.inputDevice = index;
    // Re-validate and update step completeness.
    const ValidationReport r = validateDeviceSelection();
    auto& step = [&]() -> WizardStepViewModel& {
        for (auto& s : vm_.steps)
            if (s.step == WizardStep::AudioDevice) return s;
        return vm_.steps[1];
    }();
    step.isComplete  = !r.hasBlockingIssues();
    step.hasError    = r.hasBlockingIssues();
    step.errorMessage = step.hasError && !r.issues.empty()
        ? r.issues.front().summary : "";
    refreshNavigation();
    notify();
}

void SetupWizardPresenter::setOutputDevice(int index) {
    delta_.outputDevice = index;
    setInputDevice(delta_.inputDevice);   // Triggers combined re-validation.
}

ValidationReport SetupWizardPresenter::validateDeviceSelection() const {
    AudioStreamRequest req;
    req.inputDevice   = delta_.inputDevice;
    req.outputDevice  = delta_.outputDevice;
    req.inputChannels = vm_.mode == OperatingMode::Games ? 8 : 2;
    req.outputChannels = 2;
    req.sampleRate     = config_.engine.sampleRate;

    const DeviceValidationReport dvr = deviceMgr_.validateSelection(req);
    ValidationReport report;
    for (const auto& issue : dvr.issues) {
        ValidationIssue vi;
        vi.code        = issue.code;
        vi.component   = "audio";
        vi.status      = issue.blocking ? ValidationStatus::Failed : ValidationStatus::Warning;
        vi.severity    = issue.blocking ? ValidationSeverity::Error : ValidationSeverity::Warning;
        vi.summary     = issue.summary;
        vi.detail      = issue.detail;
        vi.remediation = issue.remediation;
        report.add(vi);
    }
    return report;
}

// ── HeadTracker step ──────────────────────────────────────────────────────────

void SetupWizardPresenter::setTrackerHost(const std::string& host) {
    delta_.trackerHost = host;
}

void SetupWizardPresenter::setTrackerPort(int port) {
    delta_.trackerPort = port;
}

// ── Assets step ───────────────────────────────────────────────────────────────

void SetupWizardPresenter::setHrtfPath(const std::string& path) {
    delta_.hrtfPath = path;
    auto& step = [&]() -> WizardStepViewModel& {
        for (auto& s : vm_.steps)
            if (s.step == WizardStep::Assets) return s;
        return vm_.steps.back();
    }();
    const bool valid = validateHrtfPath();
    step.isComplete  = valid;
    step.hasError    = !valid && !path.empty();
    step.errorMessage = step.hasError ? "File not found or invalid extension (.sofa)" : "";
    refreshNavigation();
    notify();
}

bool SetupWizardPresenter::validateHrtfPath() const {
    if (delta_.hrtfPath.empty()) return true;   // Empty = use default.
    namespace fs = std::filesystem;
    const fs::path p{delta_.hrtfPath};
    return fs::exists(p) && p.extension() == ".sofa";
}

} // namespace sht
