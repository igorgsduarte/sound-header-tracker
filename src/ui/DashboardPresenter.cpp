#include "ui/DashboardPresenter.h"

#include "app/ModeCapabilities.h"
#include "app/PresetCatalog.h"

namespace sht {

DashboardPresenter::DashboardPresenter(AppStateMachine&     stateMachine,
                                       IAppServices&        services,
                                       const DeviceManager& deviceManager)
    : sm_(stateMachine)
    , services_(services)
    , deviceMgr_(deviceManager)
{}

void DashboardPresenter::refresh() {
    vm_ = DashboardViewModel{};

    const auto profileOpt = services_.activeProfile();
    if (profileOpt) {
        vm_.mode              = profileOpt->mode;
        vm_.activeProfileId   = profileOpt->id;
        vm_.activeProfileName = profileOpt->name;
        vm_.activePresetId    = profileOpt->activePresetId;
        vm_.tracker.host      = profileOpt->tracker.host;
        vm_.tracker.port      = profileOpt->tracker.port;
    }

    vm_.availableProfiles = services_.listProfiles();
    vm_.availablePresets  = services_.presetsForMode(vm_.mode);
    vm_.pipelineStatus    = services_.pipelineStatus();
    vm_.tracker.active    = vm_.pipelineStatus.trackerActive;
    vm_.healthReport      = services_.validateForMode(vm_.mode);
    vm_.isSafeMode        = sm_.isSafeMode();

    buildDeviceSummary();
    vm_.processingEnabled   = services_.isProcessingEnabled();
    vm_.canEnableProcessing = vm_.devices.inputValid && vm_.devices.outputValid;

    // Populate driver installation status when a DriverManager is available.
    if (driverMgr_) {
        vm_.driverInstalled  = driverMgr_->isInstalled();
        vm_.driverStatusNote = driverMgr_->statusDescription();
    } else {
        vm_.driverInstalled  = false;
        vm_.driverStatusNote = "Driver status unavailable.";
    }

    // Include spatial radar snapshot if enabled.
    vm_.spatialRadar = services_.spatialRadarSnapshot();

    notify();
}

void DashboardPresenter::buildDeviceSummary() {
    const auto& devs = deviceMgr_.devices();
    const int   in   = deviceMgr_.inputIndex();
    const int   out  = deviceMgr_.outputIndex();

    auto find = [&](int idx) -> const AudioDeviceInfo* {
        for (const auto& d : devs)
            if (d.index == idx) return &d;
        return nullptr;
    };

    const ModeRequirements req = requirementsFor(vm_.mode);

    if (const auto* d = find(in)) {
        vm_.devices.inputName     = d->name;
        vm_.devices.inputChannels = d->maxInputChannels;
        vm_.devices.inputValid    = d->maxInputChannels >= req.minInputChannels;
    } else {
        vm_.devices.inputName  = "(none selected)";
        vm_.devices.inputValid = false;
    }

    if (const auto* d = find(out)) {
        vm_.devices.outputName     = d->name;
        vm_.devices.outputChannels = d->maxOutputChannels;
        vm_.devices.outputValid    = d->maxOutputChannels >= req.minOutputChannels;
    } else {
        vm_.devices.outputName  = "(none selected)";
        vm_.devices.outputValid = false;
    }
}

void DashboardPresenter::switchMode(OperatingMode mode) {
    vm_.mode = mode;
    requestRevalidation();
}

bool DashboardPresenter::applyPreset(const std::string& presetId) {
    if (!services_.applyPreset(presetId)) return false;
    vm_.activePresetId = presetId;
    vm_.pipelineStatus = services_.pipelineStatus();
    notify();
    return true;
}

bool DashboardPresenter::switchProfile(const std::string& profileId) {
    if (!services_.switchToProfile(profileId)) return false;
    refresh();
    return true;
}

void DashboardPresenter::requestRevalidation() {
    // The state machine re-enters Validating from Dashboard.
    sm_.send(AppEvent::ValidationStarted);
    vm_.healthReport = services_.validateForMode(vm_.mode);
    notify();
}

void DashboardPresenter::toggleProcessing() {
    if (vm_.processingEnabled) {
        services_.disableProcessing();
    } else if (vm_.canEnableProcessing) {
        services_.enableProcessing();
    }
    vm_.processingEnabled = services_.isProcessingEnabled();
    vm_.pipelineStatus    = services_.pipelineStatus();
    notify();
}

// ─────────────────────────────────────────────────────────────────────────────
// Spatial radar actions
// ─────────────────────────────────────────────────────────────────────────────

void DashboardPresenter::toggleSpatialRadar() {
    const bool newState = !services_.isSpatialRadarEnabled();
    services_.setSpatialRadarEnabled(newState);
    vm_.spatialRadar = services_.spatialRadarSnapshot();
    notify();
}

void DashboardPresenter::refreshSpatialRadar() {
    // Skip refresh when radar is disabled to avoid unnecessary processing.
    if (!services_.isSpatialRadarEnabled()) return;

    vm_.spatialRadar = services_.spatialRadarSnapshot();
    notify();
}

} // namespace sht
