#pragma once

#include "app/AppServices.h"
#include "app/DriverManager.h"
#include "app/OperatingMode.h"
#include "app/PresetCatalog.h"
#include "app/ProfileModel.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"
#include "ui/AppStateMachine.h"
#include "ui/SpatialRadarViewModel.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// Device summary shown in the dashboard header.
// ─────────────────────────────────────────────────────────────────────────────
struct DeviceSummary {
    std::string inputName;
    int         inputChannels  = 0;
    std::string outputName;
    int         outputChannels = 0;
    bool        inputValid     = false;
    bool        outputValid    = false;
};

// ─────────────────────────────────────────────────────────────────────────────
// Tracker health shown in the dashboard status bar.
// ─────────────────────────────────────────────────────────────────────────────
struct TrackerHealth {
    bool        active        = false;
    std::string host;
    int         port          = 4242;
    double      lastPacketAgo = 0.0;   // Seconds since last UDP packet.
};

// ─────────────────────────────────────────────────────────────────────────────
// Immutable snapshot consumed by the dashboard view.
// ─────────────────────────────────────────────────────────────────────────────
struct DashboardViewModel {
    OperatingMode           mode = OperatingMode::Games;
    std::string             activeProfileId;
    std::string             activeProfileName;
    std::vector<AppProfile> availableProfiles;

    std::vector<Preset>     availablePresets;
    std::string             activePresetId;

    PipelineStatus          pipelineStatus;
    DeviceSummary           devices;
    TrackerHealth           tracker;

    ValidationReport        healthReport;

    bool                    isSafeMode = false;
    std::string             safeModeReason;

    // Audio processing toggle state.
    // The UI should show an enabled button only when canEnableProcessing is true.
    bool                    processingEnabled    = false;
    bool                    canEnableProcessing  = false;

    // SHT Virtual Audio driver installation status.
    // When false in Games mode, the UI should prompt the user to reinstall SHT.
    bool                    driverInstalled      = false;
    std::string             driverStatusNote;

    // ── Spatial radar visualization ──────────────────────────────────────────
    // Contains head orientation, sound source positions, and enable state.
    // Update this at ~10-30 Hz via DashboardPresenter::refreshSpatialRadar().
    SpatialRadarViewModel   spatialRadar;
};

// ─────────────────────────────────────────────────────────────────────────────
// DashboardPresenter
//
// Reads state from IAppServices and the AppStateMachine, builds the
// DashboardViewModel, and exposes actions (mode switch, preset apply,
// profile switch, open settings, run preflight).
// ─────────────────────────────────────────────────────────────────────────────
class DashboardPresenter {
public:
    using ViewModelChanged = std::function<void(const DashboardViewModel&)>;

    DashboardPresenter(AppStateMachine& stateMachine,
                       IAppServices&    services,
                       const DeviceManager& deviceManager);

    void onViewModelChanged(ViewModelChanged cb) { onChange_ = std::move(cb); }

    // Rebuild the full view model from current state.
    void refresh();

    [[nodiscard]] const DashboardViewModel& viewModel() const noexcept { return vm_; }

    // ── User actions ─────────────────────────────────────────────────────────

    // Switch the operating mode.  Triggers re-validation via the state machine.
    void switchMode(OperatingMode mode);

    // Apply a preset by ID.  Returns false if not found or pipeline not running.
    bool applyPreset(const std::string& presetId);

    // Switch to a different profile.  Re-validates and refreshes the dashboard.
    bool switchProfile(const std::string& profileId);

    // Request re-validation (e.g. after the user changes settings).
    void requestRevalidation();

    // Toggle audio processing on/off.
    // Enabling is a no-op when canEnableProcessing is false.
    void toggleProcessing();

    // ── Spatial radar actions ────────────────────────────────────────────────

    // Toggle spatial radar visualization on/off.
    // When disabled, spatialRadarSnapshot() returns an empty snapshot,
    // reducing processing overhead during gameplay.
    void toggleSpatialRadar();

    // Refresh only the spatial radar portion of the view model.
    // Call this at ~10-30 Hz from the UI while the radar is visible.
    // Does nothing when the radar is disabled.
    void refreshSpatialRadar();

    // Inject the driver manager so the dashboard can show installation status.
    // Optional — call before the first refresh().
    void setDriverManager(const DriverManager* dm) noexcept { driverMgr_ = dm; }

private:
    AppStateMachine&      sm_;
    IAppServices&         services_;
    const DeviceManager&  deviceMgr_;
    const DriverManager*  driverMgr_ = nullptr;
    DashboardViewModel   vm_;
    ViewModelChanged     onChange_;

    void buildDeviceSummary();
    void notify() { if (onChange_) onChange_(vm_); }
};

} // namespace sht
