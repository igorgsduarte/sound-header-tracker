#pragma once

#include "app/AppServices.h"
#include "app/Config.h"
#include "app/DependencyValidator.h"
#include "app/DriverManager.h"
#include "app/OperatingMode.h"
#include "app/PresetCatalog.h"
#include "app/ProfileModel.h"
#include "app/ProfileStore.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"
#include "audio/WASAPIContext.h"
#include "pipeline/IPipeline.h"
#include "tracking/OpenTrackUDP.h"
#include "ui/AppStateMachine.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// AppController
//
// Concrete implementation of IAppServices.  Owns the application lifecycle:
//   • WASAPIContext (COM + IMMDeviceEnumerator)
//   • DeviceManager
//   • Active pipeline (GameModePipeline or MusicModePipeline)
//   • Profile/preset state
//
// The GUI layer talks exclusively through IAppServices; it never touches the
// core engine objects directly.
//
// Profile persistence strategy (F3-07):
//   - On startup, loadStartupProfile() loads the last valid profile from
//     the AppConfig and stores it as the active profile.
//   - persistActiveProfile() serialises any in-memory changes back to the
//     config path so they survive restarts.
//   - If the saved profile is invalid, recoverSafeProfile() installs a
//     built-in fallback and notifies the state machine → SafeMode.
// ─────────────────────────────────────────────────────────────────────────────
class AppController final : public IAppServices {
public:
    // configPath is persisted when the user saves changes.
    AppController(AppStateMachine& stateMachine,
                  AppConfig        config,
                  std::string      configPath);

    ~AppController() override;

    // ── IAppServices ─────────────────────────────────────────────────────────

    [[nodiscard]] ValidationReport validateForMode(OperatingMode mode) const override;

    [[nodiscard]] std::vector<AppProfile>   listProfiles()  const override;
    [[nodiscard]] std::optional<AppProfile> activeProfile() const override;
    [[nodiscard]] bool switchToProfile(const std::string& profileId) override;

    [[nodiscard]] std::vector<Preset> presetsForMode(OperatingMode mode) const override;
    [[nodiscard]] bool applyPreset(const std::string& presetId) override;

    [[nodiscard]] PipelineStatus pipelineStatus() const override;

    [[nodiscard]] std::vector<AudioDeviceInfo> listDevices() const override;

    // ── IAppServices: spatial radar visualization ────────────────────────────
    [[nodiscard]] SpatialRadarViewModel spatialRadarSnapshot() const override;
    void setSpatialRadarEnabled(bool enabled) override;
    [[nodiscard]] bool isSpatialRadarEnabled() const override;

    // ── Lifecycle helpers used by the bootstrap / UI shell ───────────────────

    // Initialise WASAPIContext and enumerate devices.
    // Must be called once before any other method.
    [[nodiscard]] bool initialise();

    // Load (or recover) the startup profile.
    // Returns false if no valid profile could be found → triggers SafeMode.
    [[nodiscard]] bool loadStartupProfile();

    // Build and start the pipeline for the active profile.
    [[nodiscard]] bool startPipeline();

    // Gracefully stop the current pipeline.
    void stopPipeline();

    // ── IAppServices: processing toggle ──────────────────────────────────────
    [[nodiscard]] bool isProcessingEnabled() const override;
    // Returns false when no valid input/output devices are configured.
    [[nodiscard]] bool enableProcessing()          override;
    void               disableProcessing()         override;

    // Apply a WizardConfigDelta produced by SetupWizardPresenter.
    // Updates the in-memory config; does not persist to disk.
    void applyConfigDelta(int inputDevice,
                          int outputDevice,
                          const std::string& trackerHost,
                          int trackerPort,
                          const std::string& hrtfPath,
                          bool trackingEnabled);

    // Update audio engine settings in-memory. Does not restart the pipeline; a restart
    // is required for sampleRate/bufferSize/exclusiveOutput changes to take effect.
    // Call persistConfig() afterwards to save to disk.
    void applyAudioSettings(double sampleRate, int bufferSize,
                            float smoothingFactor, bool exclusiveOutput, bool nearFieldEnabled,
                            float headCircumferenceCm, bool itdEnabled, bool hrtfInterpolationEnabled,
                            double lossTimeoutMs, double returnToNeutralMs);

    // Update app preferences (tray, start-with-OS, hotkeys).
    // setStartWithOS() is called automatically when startWithOS changes.
    void applyAppPreferences(bool minimizeToTray, bool startWithOS, bool hotkeysEnabled);

    // Persist the in-memory config to configPath_.
    // Returns false if the write fails.
    [[nodiscard]] bool persistConfig() const;
    [[nodiscard]] const AppConfig& config() const noexcept { return config_; }
    // Returns true when both an input and output device have been selected.
    [[nodiscard]] bool devicesConfigured() const noexcept;

    // Last pipeline or validation error (empty if none).
    [[nodiscard]] const std::string& lastError() const noexcept { return lastError_; }
    void clearLastError() noexcept { lastError_.clear(); }

    // Start / stop the head-tracker on the active pipeline without restarting audio.
    void startTrackerOnPipeline();
    void stopTrackerOnPipeline();

    // Zero the tracker orientation on the active pipeline.
    void zeroTrackerOnPipeline() noexcept;

    // Apply smoothing factor to the running pipeline without restarting audio.
    void updateSmoothingFactor(float v) noexcept;

    // Switch to the ASIO/FlexASIO backend at runtime.
    // Re-enumerates ASIO drivers, writes FlexASIO.toml, and restarts the pipeline.
    // Returns false (and sets lastError_) when FlexASIO is not installed.
    [[nodiscard]] bool activateFlexASIO();

    // Access the device manager (needed by presenters that enumerate devices).
    [[nodiscard]] DeviceManager& deviceManager() noexcept { return deviceMgr_; }
    [[nodiscard]] const DeviceManager& deviceManager() const noexcept { return deviceMgr_; }

    // Access the driver manager (query SHTVirtualAudio.sys install state).
    [[nodiscard]] const DriverManager& driverManager() const noexcept { return driverMgr_; }

private:
    // Select ASIO/FlexASIO backend automatically and write FlexASIO.toml.
    // Returns true when FlexASIO is present and the backend was configured.
    bool autoSelectASIOBackend();

    // WASAPI fallback: scan the device list for a recognisable virtual cable
    // and select it as the capture input.
    void autoSelectWASAPIDevices();

    // Resolve the path to a bundled FlexASIO-setup.exe next to the executable.
    // Returns an empty string if no installer can be found.
    [[nodiscard]] static std::string resolveFlexASIOInstallerPath();
    AppStateMachine&  sm_;
    AppConfig         config_;
    std::string       configPath_;
    std::string       lastError_;

    WASAPIContext     wasapi_;
    DeviceManager     deviceMgr_;
    DriverManager     driverMgr_;
    DependencyValidator validator_;
    ProfileStore      profileStore_;

    std::vector<AppProfile> profiles_;
    std::optional<AppProfile> activeProfile_;
    std::unique_ptr<IPipeline> pipeline_;

    // Global tracker: always running, independent of the audio pipeline.
    // Pipelines borrow this pointer via setExternalTracker().
    OpenTrackUDP globalTracker_;

    // Spatial radar visualization state.
    bool spatialRadarEnabled_ = true;

    // Rebuild pipeline for the given profile.
    [[nodiscard]] std::unique_ptr<IPipeline> buildPipeline(const AppProfile& profile);

    // Install a minimal in-memory safe profile so the app can partially run.
    void installSafeProfile();

    // Write / remove the HKCU Run entry for start-with-OS.
    void setStartWithOS(bool enabled);
};

} // namespace sht
