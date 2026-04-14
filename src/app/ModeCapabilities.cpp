#include "app/ModeCapabilities.h"

namespace sht {

ModeRequirements requirementsFor(OperatingMode mode) noexcept {
    switch (mode) {
        case OperatingMode::Games: {
            ModeRequirements r;
            r.mode                      = OperatingMode::Games;
            r.trackingRequired          = true;
            r.trackingSupported         = true;
            r.requiredInputChannels     = 8;  // 7.1 surround
            r.minInputChannels          = 8;
            r.maxInputChannels          = 8;
            r.requiredOutputChannels    = 2;  // binaural stereo
            r.minOutputChannels         = 2;
            r.virtualDeviceRequired     = false;
            r.virtualDeviceRecommended  = true;
            r.hrtfRequired              = false;
            r.hrtfSupported             = true;
            r.description =
                "7.1 surround input with active head tracking and binaural rendering.";
            return r;
        }
        case OperatingMode::Music: {
            ModeRequirements r;
            r.mode                      = OperatingMode::Music;
            r.trackingRequired          = false;
            r.trackingSupported         = true;
            r.requiredInputChannels     = -1;  // flexible: 1..8
            r.minInputChannels          = 1;
            r.maxInputChannels          = 8;
            r.requiredOutputChannels    = 2;
            r.minOutputChannels         = 2;
            r.virtualDeviceRequired     = false;
            r.virtualDeviceRecommended  = false;
            r.hrtfRequired              = false;
            r.hrtfSupported             = true;
            r.description =
                "Flexible stereo input with optional head tracking and binaural rendering.";
            return r;
        }
    }
    return {};
}

} // namespace sht
