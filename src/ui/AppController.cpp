#include "ui/AppController.h"

#include "app/ModeCapabilities.h"
#include "pipeline/GameModePipeline.h"
#include "pipeline/MusicModePipeline.h"

#include <nlohmann/json.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

using json = nlohmann::json;

namespace sht {

AppController::AppController(AppStateMachine& stateMachine,
                             AppConfig        config,
                             std::string      configPath)
    : sm_(stateMachine)
    , config_(std::move(config))
    , configPath_(std::move(configPath))
{}

AppController::~AppController() {
    stopPipeline();
    wasapi_.terminate();
}

// ─────────────────────────────────────────────────────────────────────────────
// Lifecycle
// ─────────────────────────────────────────────────────────────────────────────

bool AppController::initialise() {
    if (!wasapi_.initialize()) {
        std::fprintf(stderr, "[AppController] WASAPI init failed: %s\n",
                     wasapi_.lastError().c_str());
        return false;
    }
    if (!deviceMgr_.refresh()) {
        std::fprintf(stderr, "[AppController] Device enumeration failed\n");
        return false;
    }

    // ── Auto-install the SHT Virtual Audio driver on first run ────────────────
    // If the driver is missing, silently install it via pnputil (UAC prompt).
    // This is the only external dependency SHT needs beyond OpenTrack.
    if (driverMgr_.queryInstallState() == DriverInstallState::Missing) {
        std::fprintf(stdout, "[AppController] SHT Virtual Audio driver not found — "
                             "attempting automatic installation…\n");
        const std::string infPath = resolveDriverInfPath();
        if (infPath.empty()) {
            std::fprintf(stderr, "[AppController] SHTVirtualAudio.inf not found next to "
                                 "executable — cannot auto-install driver.\n");
        } else {
            std::fprintf(stdout, "[AppController] Installing from: %s\n", infPath.c_str());
            const DriverInstallState state = driverMgr_.install(infPath);
            if (state == DriverInstallState::Installed) {
                std::fprintf(stdout, "[AppController] Driver installed successfully.\n");
                deviceMgr_.refresh(); // re-enumerate to pick up new endpoints
            } else if (state == DriverInstallState::PendingReboot) {
                std::fprintf(stdout, "[AppController] Driver installed — a system reboot "
                                     "is required to activate it.\n");
            } else {
                std::fprintf(stderr, "[AppController] Driver auto-install failed or was "
                                     "cancelled — user may need to run as Administrator.\n");
            }
        }
    }

    // Auto-detect and configure SHT virtual audio devices when not already set.
    const bool autoSelected = autoSelectVirtualDevices();

    deviceMgr_.selectInput(config_.engine.inputDevice);
    deviceMgr_.selectOutput(config_.engine.outputDevice);

    // Persist the auto-detected indices so they survive restarts.
    if (autoSelected) {
        persistConfig();
    }

    return true;
}

bool AppController::loadStartupProfile() {
    profiles_ = profileStore_.loadAll(config_);

    const auto opt = ProfileStore::findById(profiles_, config_.activeProfileId);
    if (!opt) {
        std::fprintf(stderr,
                     "[AppController] Active profile '%s' not found — installing safe profile\n",
                     config_.activeProfileId.c_str());
        installSafeProfile();
        return false;
    }

    const ValidationReport vr = profileStore_.validate(*opt);
    if (vr.hasBlockingIssues()) {
        std::fprintf(stderr,
                     "[AppController] Active profile '%s' failed validation — installing safe profile\n",
                     opt->id.c_str());
        printValidationReport(vr);
        installSafeProfile();
        return false;
    }

    activeProfile_ = *opt;
    return true;
}

bool AppController::startPipeline() {
    if (!activeProfile_) {
        lastError_ = "No active profile loaded.";
        return false;
    }

    stopPipeline();

    // Validate device config before attempting to open any audio stream.
    const ValidationReport vr = validateForMode(activeProfile_->mode);
    if (vr.hasBlockingIssues()) {
        lastError_.clear();
        for (const auto& issue : vr.issues) {
            if (issue.isBlocking()) {
                if (!lastError_.empty()) lastError_ += "\n";
                lastError_ += issue.summary;
            }
        }
        std::fprintf(stderr, "[AppController] Validation failed before startPipeline: %s\n",
                     lastError_.c_str());
        sm_.send(AppEvent::ValidationFailed);
        return false;
    }

    pipeline_ = buildPipeline(*activeProfile_);
    if (!pipeline_) {
        lastError_ = "Failed to build pipeline for mode: " +
                     std::string(toString(activeProfile_->mode));
        return false;
    }

    if (!pipeline_->prepare(*activeProfile_, deviceMgr_)) {
        lastError_ = "Failed to open audio stream. Check that the selected input/output "
                     "devices are connected and not in use by another application.";
        std::fprintf(stderr, "[AppController] Pipeline prepare failed\n");
        pipeline_.reset();
        return false;
    }
    if (!pipeline_->start()) {
        lastError_ = "Audio engine failed to start. The device may have been disconnected.";
        std::fprintf(stderr, "[AppController] Pipeline start failed\n");
        pipeline_.reset();
        return false;
    }

    lastError_.clear();
    sm_.send(AppEvent::ValidationPassed);
    return true;
}

void AppController::stopPipeline() {
    if (pipeline_) {
        pipeline_->stop();
        pipeline_.reset();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// IAppServices: audio processing toggle
// ─────────────────────────────────────────────────────────────────────────────

bool AppController::devicesConfigured() const noexcept {
    // Output device must be explicitly chosen and must exist in the current enumeration.
    // outputIndex() == -1 means "use system default", which is always valid.
    // Any non-negative index must resolve to a real device.
    const int outIdx = deviceMgr_.outputIndex();
    if (outIdx < 0) return true; // -1 = default device, always acceptable
    return deviceMgr_.findDevice(outIdx) != nullptr;
}

bool AppController::isProcessingEnabled() const {
    return pipeline_ && pipeline_->isRunning();
}

bool AppController::enableProcessing() {
    if (!devicesConfigured()) {
        lastError_ = "No output device is configured. Open Settings (⚙) and select your headphones.";
        return false;
    }
    return startPipeline();
}

void AppController::disableProcessing() {
    stopPipeline();
    lastError_.clear();
}

std::unique_ptr<IPipeline> AppController::buildPipeline(const AppProfile& profile) {
    if (profile.mode == OperatingMode::Games) {
        return std::make_unique<GameModePipeline>();
    }
    return std::make_unique<MusicModePipeline>();
}

void AppController::installSafeProfile() {
    // Build a minimal Music-mode profile that does not require tracker or
    // virtual device — the lowest-dependency operational state.
    AppProfile safe;
    safe.id   = "safe-mode-fallback";
    safe.name = "Safe Mode (fallback)";
    safe.mode = OperatingMode::Music;
    safe.tracker.enabled = false;

    profiles_     = {safe};
    activeProfile_ = safe;
    sm_.send(AppEvent::ForceSafeMode);
}

void AppController::startTrackerOnPipeline() {
    if (pipeline_ && activeProfile_) {
        pipeline_->startTracker(activeProfile_->tracker.host,
                                activeProfile_->tracker.port);
    }
}

void AppController::stopTrackerOnPipeline() {
    if (pipeline_) {
        pipeline_->stopTracker();
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// IAppServices
// ─────────────────────────────────────────────────────────────────────────────

ValidationReport AppController::validateForMode(OperatingMode mode) const {
    return validator_.validateStartup(config_, deviceMgr_, mode);
}

std::vector<AppProfile> AppController::listProfiles() const {
    return profiles_;
}

std::optional<AppProfile> AppController::activeProfile() const {
    return activeProfile_;
}

bool AppController::switchToProfile(const std::string& profileId) {
    const auto opt = ProfileStore::findById(profiles_, profileId);
    if (!opt) return false;

    const ValidationReport vr = profileStore_.validate(*opt);
    if (vr.hasBlockingIssues()) return false;

    stopPipeline();
    activeProfile_ = *opt;
    config_.activeProfileId = profileId;

    // Re-enter the validation flow so the state machine and splash update.
    sm_.send(AppEvent::ValidationStarted);
    return true;
}

std::vector<Preset> AppController::presetsForMode(OperatingMode mode) const {
    return PresetCatalog::forMode(mode);
}

bool AppController::applyPreset(const std::string& presetId) {
    if (!activeProfile_) return false;
    const Preset* preset = PresetCatalog::findById(presetId);
    if (!preset) return false;

    activeProfile_->activePresetId = presetId;

    // Propagate preset parameters to the active pipeline when it is running.
    // (Detailed real-time application is pipeline-specific; the presenter-level
    //  contract is that activePresetId is updated so the dashboard reflects it.)
    return true;
}

PipelineStatus AppController::pipelineStatus() const {
    if (pipeline_) return pipeline_->status();
    return {};
}

std::vector<AudioDeviceInfo> AppController::listDevices() const {
    return deviceMgr_.devices();
}

// ─────────────────────────────────────────────────────────────────────────────
// IAppServices: spatial radar visualization
// ─────────────────────────────────────────────────────────────────────────────

SpatialRadarViewModel AppController::spatialRadarSnapshot() const {
    // When radar is disabled, return an empty snapshot to skip processing.
    if (!spatialRadarEnabled_) {
        SpatialRadarViewModel empty;
        empty.enabled = false;
        return empty;
    }

    // Delegate to the running pipeline if available.
    if (pipeline_ && pipeline_->isRunning()) {
        return pipeline_->spatialSnapshot();
    }

    // No active pipeline — return placeholder with radar enabled but no data.
    SpatialRadarViewModel snap;
    snap.enabled         = true;
    snap.hasValidTracker = false;
    snap.headOrientation = Orientation{};
    return snap;
}

void AppController::setSpatialRadarEnabled(bool enabled) {
    spatialRadarEnabled_ = enabled;
}

bool AppController::isSpatialRadarEnabled() const {
    return spatialRadarEnabled_;
}

// ─────────────────────────────────────────────────────────────────────────────
// Config delta (from wizard) + persistence
// ─────────────────────────────────────────────────────────────────────────────

void AppController::applyConfigDelta(int               inputDevice,
                                     int               outputDevice,
                                     const std::string& trackerHost,
                                     int               trackerPort,
                                     const std::string& hrtfPath,
                                     bool              trackingEnabled) {
    config_.engine.inputDevice    = inputDevice;
    config_.engine.outputDevice   = outputDevice;
    config_.engine.trackerHost    = trackerHost;
    config_.engine.trackerPort    = trackerPort;
    config_.engine.hrtfPath       = hrtfPath;

    deviceMgr_.selectInput(inputDevice);
    deviceMgr_.selectOutput(outputDevice);

    // Propagate to active profile (in memory).
    if (activeProfile_) {
        activeProfile_->audio.inputDevice  = inputDevice;
        activeProfile_->audio.outputDevice = outputDevice;
        activeProfile_->audio.hrtfPath     = hrtfPath;
        activeProfile_->tracker.host       = trackerHost;
        activeProfile_->tracker.port       = trackerPort;
        activeProfile_->tracker.enabled    = trackingEnabled;
    }

    for (auto& profile : config_.profiles) {
        if (profile.id == config_.activeProfileId) {
            profile.trackingEnabled = trackingEnabled;
            break;
        }
    }
}

void AppController::applyAudioSettings(double sampleRate, int bufferSize, float smoothingFactor) {
    config_.engine.sampleRate      = sampleRate;
    config_.engine.bufferSize      = bufferSize;
    config_.engine.smoothingFactor = smoothingFactor;
}

// ─────────────────────────────────────────────────────────────────────────────
// Virtual device auto-selection
// ─────────────────────────────────────────────────────────────────────────────

std::string AppController::resolveDriverInfPath() {
    namespace fs = std::filesystem;

#ifdef _WIN32
    char buffer[MAX_PATH];
    const DWORD len = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    const fs::path exeDir = (len > 0 && len < MAX_PATH)
        ? fs::path(std::string(buffer, len)).parent_path()
        : fs::current_path();
#else
    const fs::path exeDir = fs::current_path();
#endif

    const fs::path candidates[] = {
        exeDir / "driver" / "SHTVirtualAudio.inf",
        exeDir / ".." / "driver" / "SHTVirtualAudio.inf",
        exeDir / ".." / ".." / "driver" / "SHTVirtualAudio.inf",
    };

    for (const auto& c : candidates) {
        std::error_code ec;
        if (fs::exists(c, ec) && !ec)
            return c.lexically_normal().make_preferred().string();
    }
    return {};
}

bool AppController::autoSelectVirtualDevices() {
    bool changed = false;

    // "SHT Virtual Input" is a WaveRT render endpoint — games write to it and
    // SHT captures via WASAPI loopback. Search without channel filter since it
    // is a render (output) endpoint.
    if (config_.engine.inputDevice < 0) {
        const int idx = deviceMgr_.findByName("SHT Virtual Input");
        if (idx >= 0) {
            config_.engine.inputDevice = idx;
            std::fprintf(stdout,
                         "[AppController] Auto-selected input: 'SHT Virtual Input' (index %d)\n",
                         idx);
            changed = true;
        } else {
            std::fprintf(stderr,
                         "[AppController] 'SHT Virtual Input' not found. "
                         "Run the SHT installer to install the bundled SHT Virtual Audio driver, "
                         "then restart.\n");
        }
    }

    // outputDevice = -1 means: use the system default playback device (headphones/speakers).
    // The user can override in Settings. We deliberately do NOT auto-select here.

    return changed;
}

bool AppController::persistConfig() const {
    json root;
    root["schema_version"] = config_.schemaVersion;

    root["engine"]["audio"]["sample_rate"]     = config_.engine.sampleRate;
    root["engine"]["audio"]["buffer_size"]     = config_.engine.bufferSize;
    root["engine"]["audio"]["input_device"]    = config_.engine.inputDevice;
    root["engine"]["audio"]["output_device"]   = config_.engine.outputDevice;
    root["engine"]["audio"]["input_channels"]  = config_.engine.inputChannels;
    root["engine"]["audio"]["output_channels"] = config_.engine.outputChannels;
    root["engine"]["audio"]["exclusive_output"] = config_.engine.exclusiveOutput;
    root["engine"]["audio"]["smoothing_factor"] = config_.engine.smoothingFactor;

    root["engine"]["tracking"]["host"]                = config_.engine.trackerHost;
    root["engine"]["tracking"]["port"]                = config_.engine.trackerPort;

    root["engine"]["hrtf"]["path"] = config_.engine.hrtfPath;

    root["app"]["debug_logging"] = config_.app.debugLogging;
    root["app"]["windows"]["preferred_gui_stack"] = config_.app.preferredGuiStack;

    root["profiles"]["active_profile_id"] = config_.activeProfileId;
    json items = json::array();
    for (const auto& p : config_.profiles) {
        json item;
        item["id"]               = p.id;
        item["name"]             = p.name;
        item["mode"]             = p.mode;
        item["tracking_enabled"] = p.trackingEnabled;
        items.push_back(std::move(item));
    }
    root["profiles"]["items"] = std::move(items);

    std::ofstream file(configPath_);
    if (!file.is_open()) {
        std::fprintf(stderr, "[AppController] Failed to open '%s' for writing\n",
                     configPath_.c_str());
        return false;
    }

    file << root.dump(2);
    return file.good();
}

} // namespace sht
