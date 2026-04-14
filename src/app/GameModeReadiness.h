#pragma once

#include "app/Config.h"
#include "audio/DeviceManager.h"

#include <filesystem>
#include <string>

namespace usa {

// ─────────────────────────────────────────────────────────────────────────────
// GameModeReadiness (F4-G1)
//
// Per-component readiness flags for a Games mode session start.
// `overall` is true only when every required component is ready.
// Optional components (tracker, hrtf) have their own flags and do NOT block
// `overall`, but callers can surface them as warnings.
// ─────────────────────────────────────────────────────────────────────────────
struct GameModeReadiness {
    // Required
    bool virtualDevice     = false;  // a virtual 7.1 output device is present
    bool inputChannels     = false;  // input has >= 8 channels (7.1 source)
    bool outputDevice      = false;  // a stereo headphone output is available

    // Optional — do not block `overall`
    bool trackerConnected  = false;  // head-tracking daemon is reachable
    bool hrtfLoaded        = false;  // an HRTF dataset is configured

    // Aggregate
    bool overall           = false;

    // Diagnostic strings surfaced to the UI for failed/warning items.
    std::string virtualDeviceNote;
    std::string inputChannelNote;
    std::string outputDeviceNote;
    std::string trackerNote;
    std::string hrtfNote;
};

// Check all components and return a fully populated GameModeReadiness.
[[nodiscard]] GameModeReadiness checkGameModeReadiness(const AppConfig&     config,
                                                        const DeviceManager& deviceManager);

} // namespace usa
