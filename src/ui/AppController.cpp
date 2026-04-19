#include "ui/AppController.h"

#include "app/ASIODriverValidator.h"
#include "app/ModeCapabilities.h"
#include "audio/ASIOContext.h"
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

// Forward declaration — defined in the ASIO/FlexASIO section below.
static std::string flexASIORenderDeviceName(const DeviceManager& dm, int deviceIndex);
static std::string flexASIOLoopbackRenderName(const DeviceManager& dm,
                                              int inputDevice,
                                              int outputDevice);

AppController::AppController(AppStateMachine& stateMachine,
                             AppConfig        config,
                             std::string      configPath)
    : sm_(stateMachine)
    , config_(std::move(config))
    , configPath_(std::move(configPath))
{}

AppController::~AppController() {
    stopPipeline();
    globalTracker_.stop();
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

    // ── Auto-install FlexASIO if it is not present ────────────────────────────
    // FlexASIO is the sole external dependency for ASIO operation.  If it is
    // missing and a bundled installer is found next to the executable, install
    // it silently now — no user action required.
    if (!driverMgr_.isFlexASIOInstalled()) {
        const std::string setupExe = resolveFlexASIOInstallerPath();
        if (!setupExe.empty()) {
            std::fprintf(stdout, "[AppController] FlexASIO not found — "
                                 "auto-installing from bundled installer…\n");
            const DriverInstallState state = driverMgr_.installFlexASIO(setupExe);
            if (state == DriverInstallState::Installed) {
                std::fprintf(stdout, "[AppController] FlexASIO installed successfully.\n");
            } else {
                std::fprintf(stderr, "[AppController] FlexASIO auto-install failed or "
                                     "requires administrator rights.\n");
            }
        } else {
            std::fprintf(stderr, "[AppController] FlexASIO is not installed and no bundled "
                                 "installer was found.  Visit "
                                 "https://github.com/dechamps/FlexASIO/releases to install it.\n");
        }
    }

    // ── Enumerate ASIO drivers (FlexASIO appears here after install) ──────────
    deviceMgr_.refreshASIO();

    // ── Auto-select the ASIO/FlexASIO backend ─────────────────────────────────
    // Sets the backend to ASIO when FlexASIO is installed and writes the
    // FlexASIO.toml config for automatic loopback capture + headphone output.
    const bool asioReady = autoSelectASIOBackend();
    if (!asioReady) {
        // FlexASIO not available — fall back to WASAPI and select devices by name.
        autoSelectWASAPIDevices();
    }

    deviceMgr_.selectInput(config_.engine.inputDevice);
    deviceMgr_.selectOutput(config_.engine.outputDevice);

    // Start the global tracker immediately so the radar works even before
    // the audio pipeline is started.
    if (!globalTracker_.isRunning()) {
        if (!globalTracker_.start(config_.engine.trackerHost,
                                  static_cast<uint16_t>(config_.engine.trackerPort))) {
            std::fprintf(stderr, "[AppController] Global tracker failed to bind on %s:%d"
                                 " — radar will be unavailable until corrected\n",
                         config_.engine.trackerHost.c_str(), config_.engine.trackerPort);
        } else {
            std::fprintf(stdout, "[AppController] Global tracker started on %s:%d\n",
                         config_.engine.trackerHost.c_str(), config_.engine.trackerPort);
        }
    }

    static_cast<void>(persistConfig());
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

    // Rebuild the active profile from the current config so that any settings
    // changed since the profile was first loaded (backend, sample rate, buffer
    // size, ASIO driver name, etc.) are reflected before the pipeline opens.
    if (const auto refreshed = profileStore_.activeProfile(config_))
        *activeProfile_ = *refreshed;

    // Ensure FlexASIO.toml is up-to-date before the ASIO driver is opened.
    if (config_.engine.audioBackend == "asio") {
        const std::string outputName =
            flexASIORenderDeviceName(deviceMgr_, config_.engine.outputDevice);
        const std::string loopbackRenderName =
            flexASIOLoopbackRenderName(deviceMgr_, config_.engine.inputDevice,
                                       config_.engine.outputDevice);
        static_cast<void>(driverMgr_.writeFlexASIOConfig(loopbackRenderName, outputName,
                                                         config_.engine.bufferSize));

        // Preflight: fail early when ASIO is selected but the driver cannot be
        // instantiated (instead of surfacing this only during pipeline prepare()).
        const std::string driverName = config_.engine.asioDriverName.empty()
            ? "FlexASIO"
            : config_.engine.asioDriverName;
        ASIODriverValidator asioValidator;
        ValidationReport asioReport = asioValidator.validate(driverName);
        const ValidationReport devReport =
            asioValidator.validateDeviceManager(deviceMgr_, driverName);
        for (const auto& issue : devReport.issues) asioReport.add(issue);
        const ValidationReport instReport =
            asioValidator.validateInstantiation(driverName);
        for (const auto& issue : instReport.issues) asioReport.add(issue);

        if (asioReport.hasBlockingIssues()) {
            lastError_.clear();
            for (const auto& issue : asioReport.issues) {
                if (issue.isBlocking()) {
                    if (!lastError_.empty()) lastError_ += "\n";
                    lastError_ += issue.summary;
                }
            }
            std::fprintf(stderr,
                         "[AppController] ASIO preflight failed before startPipeline: %s\n",
                         lastError_.c_str());
            sm_.send(AppEvent::ValidationFailed);
            return false;
        }
    }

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
        const std::string pipeErr = pipeline_->lastError();
        lastError_ = pipeErr.empty()
            ? "Failed to open audio stream. Check that the selected input/output "
              "devices are connected and not in use by another application."
            : pipeErr;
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
    return pipeline_ && pipeline_->isRunning() && !pipeline_->isBypassed();
}

bool AppController::enableProcessing() {
    if (!devicesConfigured()) {
        lastError_ = "No output device is configured. Open Settings (⚙) and select your headphones.";
        return false;
    }
    // If pipeline is already running in bypass mode, simply remove the bypass.
    if (pipeline_ && pipeline_->isRunning() && pipeline_->isBypassed()) {
        pipeline_->setBypass(false);
        lastError_.clear();
        return true;
    }
    return startPipeline();
}

void AppController::disableProcessing() {
    if (pipeline_ && pipeline_->isRunning()) {
        pipeline_->setBypass(true);
        lastError_.clear();
    }
}

std::unique_ptr<IPipeline> AppController::buildPipeline(const AppProfile& profile) {
    std::unique_ptr<IPipeline> p;
    if (profile.mode == OperatingMode::Games) {
        p = std::make_unique<GameModePipeline>();
    } else {
        p = std::make_unique<MusicModePipeline>();
    }
    p->setExternalTracker(&globalTracker_);
    return p;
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
    if (!globalTracker_.isRunning() && activeProfile_) {
        if (!globalTracker_.start(activeProfile_->tracker.host,
                                  static_cast<uint16_t>(activeProfile_->tracker.port))) {
            std::fprintf(stderr, "[AppController] startTrackerOnPipeline: bind failed\n");
        }
    }
    if (pipeline_ && activeProfile_) {
        pipeline_->startTracker(activeProfile_->tracker.host,
                                activeProfile_->tracker.port);
    }
}

void AppController::stopTrackerOnPipeline() {
    globalTracker_.stop();
    if (pipeline_) {
        pipeline_->stopTracker();
    }
}

void AppController::zeroTrackerOnPipeline() noexcept {
    globalTracker_.zero();
}

void AppController::updateSmoothingFactor(float v) noexcept {
    if (pipeline_) pipeline_->setSmoothingFactor(v);
}

bool AppController::activateFlexASIO() {
    deviceMgr_.refreshASIO();
    if (!autoSelectASIOBackend()) {
        lastError_ = "FlexASIO não encontrado. Instale em: "
                     "https://github.com/dechamps/FlexASIO/releases";
        return false;
    }
    return startPipeline();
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
    // No pipeline — expose global tracker status so the radar still works.
    PipelineStatus s;
    s.trackerActive        = globalTracker_.isRunning();
    s.lastPacketGeneration = globalTracker_.lastPacketGeneration();
    return s;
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

    // No active pipeline — build snapshot from the global tracker so the
    // radar remains functional even when audio is stopped or failed.
    SpatialRadarViewModel snap;
    snap.enabled = true;
    if (globalTracker_.isRunning()) {
        snap.headOrientation = globalTracker_.getOrientation();
        snap.headPosition    = globalTracker_.getPosition();
        snap.hasValidTracker = true;
    } else {
        snap.headOrientation = Orientation{};
        snap.headPosition    = HeadPosition{};
        snap.hasValidTracker = false;
    }
    return snap;
}

void AppController::setSpatialRadarEnabled(bool enabled) {
    spatialRadarEnabled_ = enabled;
}

bool AppController::isSpatialRadarEnabled() const {
    return spatialRadarEnabled_;
}

// ─────────────────────────────────────────────────────────────────────────────
// ASIO / FlexASIO auto-configuration
// ─────────────────────────────────────────────────────────────────────────────

// Return the WASAPI-friendly render device name to embed in FlexASIO.toml.
// Only WASAPI render endpoints have meaningful names for FlexASIO; ASIO driver
// entries (e.g. "FlexASIO" itself) must never be used as the [output] device —
// that would make FlexASIO try to open itself recursively and fail.
// Returns an empty string when no valid WASAPI render device is found, which
// causes FlexASIO to fall back to the system default output.
static std::string flexASIORenderDeviceName(const DeviceManager& dm, int deviceIndex) {
    if (deviceIndex < 0) return {};
    const AudioDeviceInfo* dev = dm.findDevice(deviceIndex);
    if (!dev) return {};
    if (dev->backend != DeviceBackend::WASAPI) return {};
#ifdef _WIN32
    if (!dev->isRenderEndpoint) return {};
#endif
    return dev->name;
}

// Resolve which render endpoint should be mirrored through WASAPI loopback.
// Preference order:
//   1) Explicit inputDevice if it points to a WASAPI render endpoint.
//   2) outputDevice (legacy behavior) when no dedicated capture endpoint is set.
static std::string flexASIOLoopbackRenderName(const DeviceManager& dm,
                                               int inputDevice,
                                               int outputDevice) {
    const std::string inputRender = flexASIORenderDeviceName(dm, inputDevice);
    const std::string outputRender = flexASIORenderDeviceName(dm, outputDevice);

    // Preferred: explicit loopback source when it differs from the output endpoint.
    if (!inputRender.empty() && (outputRender.empty() || inputRender != outputRender)) {
        return inputRender;
    }

    // Avoid capturing and rendering on the same endpoint when possible.
    // This can re-introduce dry+processed bleed/feedback with loopback capture.
    for (const char* pattern : {"SHT Virtual", "CABLE Input", "CABLE In", "BlackHole"}) {
        const int idx = dm.findByName(pattern, /*requireInput=*/false, /*requireOutput=*/true);
        if (idx < 0) continue;
        const std::string candidate = flexASIORenderDeviceName(dm, idx);
        if (!candidate.empty() && candidate != outputRender) {
            return candidate;
        }
    }

    // Last resort: legacy behavior (loopback on the output endpoint itself).
    if (!outputRender.empty()) return outputRender;
    return inputRender;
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
    // Detect tracker endpoint changes before overwriting config.
    const bool trackerHostChanged = (trackerHost != config_.engine.trackerHost);
    const bool trackerPortChanged = (trackerPort != config_.engine.trackerPort);

    config_.engine.inputDevice    = inputDevice;
    config_.engine.outputDevice   = outputDevice;
    config_.engine.trackerHost    = trackerHost;
    config_.engine.trackerPort    = trackerPort;
    config_.engine.hrtfPath       = hrtfPath;

    deviceMgr_.selectInput(inputDevice);
    deviceMgr_.selectOutput(outputDevice);

    // Restart the global tracker if host/port changed.
    if (trackerHostChanged || trackerPortChanged || !globalTracker_.isRunning()) {
        globalTracker_.stop();
        if (!globalTracker_.start(trackerHost, static_cast<uint16_t>(trackerPort))) {
            std::fprintf(stderr, "[AppController] applyConfigDelta: tracker rebind failed on %s:%d\n",
                         trackerHost.c_str(), trackerPort);
        }
    }

    // When ASIO/FlexASIO is active, re-write FlexASIO.toml to point at the
    // newly selected output device — no user action required.
    // Only WASAPI render endpoints are valid TOML output names; if the user
    // selected the FlexASIO ASIO entry itself, use "" → system default output.
    if (config_.engine.audioBackend == "asio") {
        const std::string outputName = flexASIORenderDeviceName(deviceMgr_, outputDevice);
        const std::string loopbackRenderName =
            flexASIOLoopbackRenderName(deviceMgr_, inputDevice, outputDevice);
        static_cast<void>(driverMgr_.writeFlexASIOConfig(loopbackRenderName, outputName,
                                                         config_.engine.bufferSize));
    }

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

void AppController::applyAudioSettings(double sampleRate, int bufferSize,
                                       float smoothingFactor, bool exclusiveOutput,
                                       bool nearFieldEnabled, float headCircumferenceCm,
                                       bool itdEnabled, bool hrtfInterpolationEnabled,
                                       double lossTimeoutMs, double returnToNeutralMs) {
    config_.engine.sampleRate               = sampleRate;
    config_.engine.bufferSize               = bufferSize;
    config_.engine.smoothingFactor          = smoothingFactor;
    config_.engine.exclusiveOutput          = exclusiveOutput;
    config_.engine.nearFieldEnabled         = nearFieldEnabled;
    config_.engine.headCircumferenceCm      = headCircumferenceCm;
    config_.engine.itdEnabled               = itdEnabled;
    config_.engine.hrtfInterpolationEnabled = hrtfInterpolationEnabled;
    config_.engine.lossTimeoutMs            = lossTimeoutMs;
    config_.engine.returnToNeutralMs        = returnToNeutralMs;

    // Keep FlexASIO.toml in sync whenever the buffer size changes while ASIO is active.
    if (config_.engine.audioBackend == "asio") {
        const std::string outputName =
            flexASIORenderDeviceName(deviceMgr_, config_.engine.outputDevice);
        const std::string loopbackRenderName =
            flexASIOLoopbackRenderName(deviceMgr_, config_.engine.inputDevice,
                                       config_.engine.outputDevice);
        static_cast<void>(driverMgr_.writeFlexASIOConfig(loopbackRenderName, outputName,
                                                         bufferSize));
    }
}

void AppController::applyAppPreferences(bool minimizeToTray, bool startWithOS, bool hotkeysEnabled) {
    const bool startWithOSChanged = (config_.app.startWithOS != startWithOS);
    config_.app.minimizeToTray         = minimizeToTray;
    config_.app.startWithOS            = startWithOS;
    config_.app.hotkeys.hotkeysEnabled = hotkeysEnabled;
    if (startWithOSChanged) setStartWithOS(startWithOS);
}

void AppController::setStartWithOS(bool enabled) {
#ifdef _WIN32
    constexpr wchar_t kRunKey[]    = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    constexpr wchar_t kValueName[] = L"SoundHeaderTracker";

    if (enabled) {
        wchar_t exePath[MAX_PATH] = {};
        const DWORD len = GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        if (len == 0 || len >= MAX_PATH) return;
        HKEY hKey{};
        if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS)
            return;
        RegSetValueExW(hKey, kValueName, 0, REG_SZ,
                       reinterpret_cast<const BYTE*>(exePath),
                       static_cast<DWORD>((len + 1) * sizeof(wchar_t)));
        RegCloseKey(hKey);
    } else {
        HKEY hKey{};
        if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &hKey) != ERROR_SUCCESS)
            return;
        RegDeleteValueW(hKey, kValueName);
        RegCloseKey(hKey);
    }
#else
    static_cast<void>(enabled);
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
// ASIO / FlexASIO auto-configuration
// ─────────────────────────────────────────────────────────────────────────────

std::string AppController::resolveFlexASIOInstallerPath() {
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
        exeDir / "tools" / "FlexASIO-setup.exe",
        exeDir / ".." / "tools" / "FlexASIO-setup.exe",
        exeDir / "FlexASIO-setup.exe",
    };

    for (const auto& c : candidates) {
        std::error_code ec;
        if (fs::exists(c, ec) && !ec)
            return c.lexically_normal().make_preferred().string();
    }
    return {};
}

bool AppController::autoSelectASIOBackend() {
    ASIOContext ctx;
    if (ctx.enumerate() == 0 || !ctx.hasFlexASIO()) {
        std::fprintf(stderr, "[AppController] FlexASIO not found in ASIO registry — "
                             "ASIO backend unavailable. Falling back to WASAPI.\n");
        config_.engine.audioBackend  = "wasapi";
        config_.engine.asioDriverName.clear();
        return false;
    }

    config_.engine.audioBackend   = "asio";
    config_.engine.asioDriverName = "FlexASIO";
    // In ASIO mode, inputDevice (when it points to a WASAPI render endpoint)
    // defines which endpoint is mirrored via "[Loopback]" in FlexASIO input.
    // This allows decoupling capture source from the processed output endpoint.
    if (config_.engine.inputDevice < 0) {
        // Prefer known virtual render endpoints for loopback capture when available.
        for (const char* pattern : {"SHT Virtual", "CABLE Input", "CABLE In", "BlackHole"}) {
            const int idx = deviceMgr_.findByName(pattern, /*requireInput=*/false,
                                                  /*requireOutput=*/true);
            if (idx >= 0) {
                config_.engine.inputDevice = idx;
                std::fprintf(stdout, "[AppController] ASIO loopback source auto-selected '%s' (index %d)\n",
                             pattern, idx);
                break;
            }
        }
    }

    // Determine the output device friendly name for FlexASIO.toml.
    // Only WASAPI render endpoints carry a valid name; if the stored outputDevice
    // points to the FlexASIO ASIO entry itself (or is -1), use "" → system default.
    const std::string outputName =
        flexASIORenderDeviceName(deviceMgr_, config_.engine.outputDevice);
    const std::string loopbackRenderName =
        flexASIOLoopbackRenderName(deviceMgr_, config_.engine.inputDevice,
                                   config_.engine.outputDevice);

    // Write (or overwrite) FlexASIO.toml — done transparently, user never sees it.
    const bool written = driverMgr_.writeFlexASIOConfig(loopbackRenderName, outputName,
                                                        config_.engine.bufferSize);
    if (written) {
        std::fprintf(stdout, "[AppController] FlexASIO.toml written. "
                             "Input(loopback): %s%s. Output: %s\n",
                     loopbackRenderName.empty() ? "(default input)" : loopbackRenderName.c_str(),
                     loopbackRenderName.empty() ? "" : " [Loopback]",
                     outputName.empty() ? "(system default)" : outputName.c_str());
    } else {
        std::fprintf(stderr, "[AppController] Failed to write FlexASIO.toml "
                             "to %%USERPROFILE%%. Check write permissions.\n");
    }

    std::fprintf(stdout, "[AppController] ASIO backend selected (FlexASIO). "
                         "Game audio will be captured automatically via loopback.\n");
    return true;
}

void AppController::autoSelectWASAPIDevices() {
    // WASAPI fallback: look for recognisable virtual cable device names.
    if (config_.engine.inputDevice < 0) {
        for (const char* pattern : {"SHT Virtual", "CABLE Output", "BlackHole"}) {
            const int idx = deviceMgr_.findByName(pattern, /*requireInput=*/true);
            if (idx >= 0) {
                config_.engine.inputDevice = idx;
                std::fprintf(stdout, "[AppController] WASAPI fallback: auto-selected "
                                     "input '%s' (index %d)\n", pattern, idx);
                break;
            }
        }
    }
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
    root["engine"]["audio"]["near_field_enabled"] = config_.engine.nearFieldEnabled;
    root["engine"]["audio"]["head_circumference_cm"] = config_.engine.headCircumferenceCm;
    root["engine"]["audio"]["itd_enabled"] = config_.engine.itdEnabled;
    root["engine"]["audio"]["hrtf_interpolation"] = config_.engine.hrtfInterpolationEnabled;
    root["engine"]["audio"]["smoothing_factor"] = config_.engine.smoothingFactor;
    root["engine"]["audio"]["backend"]          = config_.engine.audioBackend;
    root["engine"]["audio"]["asio_driver"]      = config_.engine.asioDriverName;

    root["engine"]["tracking"]["host"]                = config_.engine.trackerHost;
    root["engine"]["tracking"]["port"]                = config_.engine.trackerPort;
    root["engine"]["tracking"]["loss_timeout_ms"]     = config_.engine.lossTimeoutMs;
    root["engine"]["tracking"]["return_to_neutral_ms"] = config_.engine.returnToNeutralMs;

    root["engine"]["hrtf"]["path"] = config_.engine.hrtfPath;

    root["app"]["debug_logging"] = config_.app.debugLogging;
    root["app"]["windows"]["preferred_gui_stack"] = config_.app.preferredGuiStack;
    root["app"]["minimize_to_tray"] = config_.app.minimizeToTray;
    root["app"]["start_with_os"]    = config_.app.startWithOS;
    root["app"]["hotkeys"]["enabled"]           = config_.app.hotkeys.hotkeysEnabled;
    root["app"]["hotkeys"]["toggle_processing"] = config_.app.hotkeys.vkToggleProcessing;
    root["app"]["hotkeys"]["toggle_tracking"]   = config_.app.hotkeys.vkToggleTracking;
    root["app"]["hotkeys"]["zero_tracker"]      = config_.app.hotkeys.vkZeroTracker;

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
