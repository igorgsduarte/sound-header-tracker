#pragma once

#include "app/OperatingMode.h"
#include "app/ProfileModel.h"
#include "app/PresetCatalog.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"
#include "ui/SpatialRadarViewModel.h"
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace sht {

// Snapshot of the running pipeline for display in the GUI.
struct PipelineStatus {
    bool        running        = false;
    bool        trackerActive  = false;
    bool        brtAvailable   = false;
    bool        brtActive      = false;
    bool        sofaLoaded     = false;
    bool        hrtfUsingFallback = false;
    double      lastCallbackMs = 0.0;
    uint64_t    dropoutCount   = 0;
    std::string activePresetId;
    // Runtime HRTF/BRT warning (for example, SOFA load failure with fallback active).
    std::string lastError;
    // Incremented by OpenTrackUDP each time a valid packet is received.
    // AppBridge compares this against its last-known value to distinguish
    // "socket bound but no data" from "actively receiving OpenTrack packets".
    uint32_t    lastPacketGeneration = 0;
};

// Pure interface consumed by the GUI layer and test doubles.
// The GUI must never call core audio/tracking APIs directly —
// all interactions go through IAppServices.
class IAppServices {
public:
    virtual ~IAppServices() = default;

    // Pre-flight validation for the given mode using current devices and config.
    [[nodiscard]] virtual ValidationReport validateForMode(OperatingMode mode) const = 0;

    // Profile management
    [[nodiscard]] virtual std::vector<AppProfile>   listProfiles()  const = 0;
    [[nodiscard]] virtual std::optional<AppProfile> activeProfile() const = 0;
    [[nodiscard]] virtual bool switchToProfile(const std::string& profileId) = 0;

    // Presets
    [[nodiscard]] virtual std::vector<Preset> presetsForMode(OperatingMode mode) const = 0;
    [[nodiscard]] virtual bool applyPreset(const std::string& presetId) = 0;

    // Pipeline lifecycle and status
    [[nodiscard]] virtual PipelineStatus pipelineStatus() const = 0;

    // Audio processing toggle.
    // enableProcessing() returns false when no valid input/output devices are
    // configured; the UI should keep the button disabled in that case.
    [[nodiscard]] virtual bool isProcessingEnabled() const = 0;
    [[nodiscard]] virtual bool enableProcessing()          = 0;
    virtual void               disableProcessing()         = 0;

    // Device enumeration
    [[nodiscard]] virtual std::vector<AudioDeviceInfo> listDevices() const = 0;

    // ── Spatial Radar Visualization ──────────────────────────────────────────
    // Query spatial data for UI visualization (lightweight snapshot).
    // Returns head orientation, sound source positions, and enable state.
    // Safe to call at ~10-30 Hz from the UI thread.
    [[nodiscard]] virtual SpatialRadarViewModel spatialRadarSnapshot() const = 0;

    // Toggle radar visualization on/off to reduce processing during gameplay.
    virtual void setSpatialRadarEnabled(bool enabled) = 0;
    [[nodiscard]] virtual bool isSpatialRadarEnabled() const = 0;
};

} // namespace sht
