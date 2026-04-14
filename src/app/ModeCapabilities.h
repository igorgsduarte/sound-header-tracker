#pragma once

#include "app/OperatingMode.h"
#include <string>

namespace usa {

struct ModeRequirements {
    OperatingMode mode;

    // Head tracking
    bool trackingRequired         = false;
    bool trackingSupported        = true;

    // Input channels (-1 = flexible)
    int  requiredInputChannels    = -1;
    int  minInputChannels         = 1;
    int  maxInputChannels         = 64;

    // Output channels
    int  requiredOutputChannels   = 2;
    int  minOutputChannels        = 2;

    // Virtual audio device
    bool virtualDeviceRequired    = false;
    bool virtualDeviceRecommended = false;

    // HRTF
    bool hrtfRequired             = false;
    bool hrtfSupported            = true;

    std::string description;
};

[[nodiscard]] ModeRequirements requirementsFor(OperatingMode mode) noexcept;

} // namespace usa
