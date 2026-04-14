#pragma once

#include "app/Config.h"
#include "app/OperatingMode.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"

#include <functional>
#include <string>
#include <vector>

namespace usa {

// ─────────────────────────────────────────────────────────────────────────────
// Settings contexts — each maps to a distinct UI panel.
// ─────────────────────────────────────────────────────────────────────────────
enum class SettingsContext {
    AudioRouting,   // Input/output device, sample rate, buffer size, channels.
    Tracking,       // OpenTrack host/port, prediction, smoothing, enabled toggle.
    Music,          // Music-mode specific options (head-locked toggle, etc.).
    Games,          // Games-mode presets defaults, preflight options.
    Diagnostics,    // Debug logging, latency readout, safe-mode trigger.
};

[[nodiscard]] inline const char* toString(SettingsContext ctx) noexcept {
    switch (ctx) {
        case SettingsContext::AudioRouting: return "audio-routing";
        case SettingsContext::Tracking:     return "tracking";
        case SettingsContext::Music:        return "music";
        case SettingsContext::Games:        return "games";
        case SettingsContext::Diagnostics:  return "diagnostics";
    }
    return "unknown";
}

// ─────────────────────────────────────────────────────────────────────────────
// Per-context view models
// ─────────────────────────────────────────────────────────────────────────────

struct AudioRoutingSettings {
    int         inputDeviceIndex  = -1;
    int         outputDeviceIndex = -1;
    double      sampleRate        = 48000.0;
    int         bufferSize        = 64;
    int         inputChannels     = 8;
    int         outputChannels    = 2;
    std::string hrtfPath;

    // Derived validation state (set by the presenter, not edited by the user).
    bool        isValid           = true;
    std::string validationSummary;
};

struct TrackingSettings {
    bool        enabled             = true;
    std::string host                = "127.0.0.1";
    int         port                = 4242;
    double      predictionHorizonMs = 7.0;
    bool        isConnected         = false;   // Live status.
};

struct MusicSettings {
    bool headLocked        = true;    // Audio world-locked vs head-locked.
    bool trackingOptional  = true;
};

struct GamesSettings {
    std::string defaultPresetId;
    bool        runPreflightOnStart = true;
    bool        virtualDeviceRequired = true;
};

struct DiagnosticsSettings {
    bool   debugLogging          = false;
    double lastCallbackMs        = 0.0;
    bool   safeModeAvailable     = true;
    std::string logFilePath;
};

// Unified settings view model used to pass any context to the UI.
struct SettingsViewModel {
    SettingsContext      context = SettingsContext::AudioRouting;
    bool                isDirty = false;   // Unsaved changes pending.

    AudioRoutingSettings audioRouting;
    TrackingSettings     tracking;
    MusicSettings        music;
    GamesSettings        games;
    DiagnosticsSettings  diagnostics;
};

// ─────────────────────────────────────────────────────────────────────────────
// SettingsPresenter
//
// Loads the current AppConfig into the view model, exposes mutation helpers
// and validates / persists changes back via a save callback.
// ─────────────────────────────────────────────────────────────────────────────
class SettingsPresenter {
public:
    using ViewModelChanged = std::function<void(const SettingsViewModel&)>;
    using SaveRequested    = std::function<bool(const SettingsViewModel&)>;

    explicit SettingsPresenter(const AppConfig& config,
                               const DeviceManager& deviceManager);

    void onViewModelChanged(ViewModelChanged cb) { onChange_  = std::move(cb); }
    void onSaveRequested(SaveRequested cb)        { onSave_    = std::move(cb); }

    // Switch the active settings panel.
    void openContext(SettingsContext ctx);

    [[nodiscard]] const SettingsViewModel& viewModel() const noexcept { return vm_; }

    // ── Mutations ────────────────────────────────────────────────────────────

    void setInputDevice(int index);
    void setOutputDevice(int index);
    void setSampleRate(double rate);
    void setBufferSize(int size);
    void setHrtfPath(const std::string& path);

    void setTrackerEnabled(bool enabled);
    void setTrackerHost(const std::string& host);
    void setTrackerPort(int port);
    void setPredictionHorizonMs(double ms);

    void setHeadLocked(bool locked);

    void setDefaultPreset(const std::string& presetId);
    void setRunPreflightOnStart(bool run);

    void setDebugLogging(bool enabled);

    // Validate current settings; returns report.
    [[nodiscard]] ValidationReport validate() const;

    // Persist changes; calls onSaveRequested callback.
    bool save();

    // Discard pending changes and reload from config.
    void discard();

private:
    const AppConfig&     config_;
    const DeviceManager& deviceMgr_;
    SettingsViewModel    vm_;
    ViewModelChanged     onChange_;
    SaveRequested        onSave_;

    void loadFromConfig();
    void markDirty()    { vm_.isDirty = true; notify(); }
    void notify()       { if (onChange_) onChange_(vm_); }
};

} // namespace usa
