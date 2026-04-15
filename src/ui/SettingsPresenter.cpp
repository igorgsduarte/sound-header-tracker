#include "ui/SettingsPresenter.h"

#include "audio/Ambisonics.h"
#include "audio/DeviceManager.h"

#include <filesystem>

namespace sht {

SettingsPresenter::SettingsPresenter(const AppConfig&     config,
                                     const DeviceManager& deviceManager)
    : config_(config)
    , deviceMgr_(deviceManager)
{
    loadFromConfig();
}

void SettingsPresenter::loadFromConfig() {
    vm_ = SettingsViewModel{};

    const auto& eng = config_.engine;
    const auto& app = config_.app;

    vm_.audioRouting.inputDeviceIndex  = eng.inputDevice;
    vm_.audioRouting.outputDeviceIndex = eng.outputDevice;
    vm_.audioRouting.sampleRate        = eng.sampleRate;
    vm_.audioRouting.bufferSize        = eng.bufferSize;
    vm_.audioRouting.inputChannels     = eng.inputChannels;
    vm_.audioRouting.outputChannels    = eng.outputChannels;
    vm_.audioRouting.hrtfPath          = eng.hrtfPath;

    vm_.tracking.host                = eng.trackerHost;
    vm_.tracking.port                = eng.trackerPort;
    vm_.tracking.predictionHorizonMs = eng.predictionHorizonMs;
    vm_.tracking.enabled             = true;

    vm_.diagnostics.debugLogging = app.debugLogging;

    vm_.isDirty = false;
}

void SettingsPresenter::openContext(SettingsContext ctx) {
    vm_.context = ctx;
    notify();
}

// ── AudioRouting mutations ─────────────────────────────────────────────────

void SettingsPresenter::setInputDevice(int index) {
    vm_.audioRouting.inputDeviceIndex = index;
    markDirty();
}

void SettingsPresenter::setOutputDevice(int index) {
    vm_.audioRouting.outputDeviceIndex = index;
    markDirty();
}

void SettingsPresenter::setSampleRate(double rate) {
    vm_.audioRouting.sampleRate = rate;
    markDirty();
}

void SettingsPresenter::setBufferSize(int size) {
    vm_.audioRouting.bufferSize = size;
    markDirty();
}

void SettingsPresenter::setHrtfPath(const std::string& path) {
    vm_.audioRouting.hrtfPath = path;
    markDirty();
}

// ── Tracking mutations ────────────────────────────────────────────────────

void SettingsPresenter::setTrackerEnabled(bool enabled) {
    vm_.tracking.enabled = enabled;
    markDirty();
}

void SettingsPresenter::setTrackerHost(const std::string& host) {
    vm_.tracking.host = host;
    markDirty();
}

void SettingsPresenter::setTrackerPort(int port) {
    vm_.tracking.port = port;
    markDirty();
}

void SettingsPresenter::setPredictionHorizonMs(double ms) {
    vm_.tracking.predictionHorizonMs = ms;
    markDirty();
}

// ── Music mutations ───────────────────────────────────────────────────────

void SettingsPresenter::setHeadLocked(bool locked) {
    vm_.music.headLocked = locked;
    markDirty();
}

// ── Games mutations ───────────────────────────────────────────────────────

void SettingsPresenter::setDefaultPreset(const std::string& presetId) {
    vm_.games.defaultPresetId = presetId;
    markDirty();
}

void SettingsPresenter::setRunPreflightOnStart(bool run) {
    vm_.games.runPreflightOnStart = run;
    markDirty();
}

// ── Diagnostics mutations ─────────────────────────────────────────────────

void SettingsPresenter::setDebugLogging(bool enabled) {
    vm_.diagnostics.debugLogging = enabled;
    markDirty();
}

// ── Validation ────────────────────────────────────────────────────────────

ValidationReport SettingsPresenter::validate() const {
    ValidationReport report;

    const auto& ar = vm_.audioRouting;

    if (ar.bufferSize < 16 || ar.bufferSize > static_cast<int>(kMaxBlockSize)) {
        report.add({
            "settings.buffer-size", "audio",
            ValidationStatus::Failed, ValidationSeverity::Error,
            "Buffer size out of range",
            "Buffer size must be between 16 and " + std::to_string(kMaxBlockSize) + " samples.",
            "Set buffer_size to a value between 16 and " + std::to_string(kMaxBlockSize) + "."
        });
    }

    const std::vector<double> validRates{22050.0, 44100.0, 48000.0, 88200.0, 96000.0};
    bool rateOk = false;
    for (double r : validRates) rateOk = rateOk || (ar.sampleRate == r);
    if (!rateOk) {
        report.add({
            "settings.sample-rate", "audio",
            ValidationStatus::Failed, ValidationSeverity::Error,
            "Unsupported sample rate",
            "Supported rates: 22050, 44100, 48000, 88200, 96000 Hz.",
            "Choose one of the supported sample rates."
        });
    }

    if (!ar.hrtfPath.empty()) {
        namespace fs = std::filesystem;
        const fs::path p{ar.hrtfPath};
        if (!fs::exists(p)) {
            report.add({
                "settings.hrtf-path", "hrtf",
                ValidationStatus::Failed, ValidationSeverity::Error,
                "HRTF file not found",
                "The configured HRTF path does not exist: " + ar.hrtfPath,
                "Select a valid .sofa file or leave the field empty to use the built-in HRTF."
            });
        }
    }

    const auto& tr = vm_.tracking;
    if (tr.enabled && tr.port < 1024) {
        report.add({
            "settings.tracker-port", "tracker",
            ValidationStatus::Warning, ValidationSeverity::Warning,
            "Tracker port is in the privileged range (<1024)",
            "Ports below 1024 require elevated privileges on some systems.",
            "Use a port >= 1024 (default: 4242)."
        });
    }

    return report;
}

// ── Persistence ───────────────────────────────────────────────────────────

bool SettingsPresenter::save() {
    const ValidationReport report = validate();
    if (report.hasBlockingIssues()) {
        vm_.audioRouting.isValid = false;
        vm_.audioRouting.validationSummary =
            report.issues.empty() ? "" : report.issues.front().summary;
        notify();
        return false;
    }

    vm_.audioRouting.isValid = true;
    vm_.audioRouting.validationSummary = {};

    if (onSave_ && !onSave_(vm_)) return false;

    vm_.isDirty = false;
    notify();
    return true;
}

void SettingsPresenter::discard() {
    loadFromConfig();
    notify();
}

} // namespace sht
