#pragma once

#include "app/Config.h"
#include "app/OperatingMode.h"
#include "app/Validation.h"

#include "audio/DeviceManager.h"

namespace sht {

class DependencyValidator {
public:
    // Validate startup pre-conditions.
    // mode is used to apply mode-specific checks (e.g. tracker is only
    // required in Games mode; stereo input is only valid in Music mode).
    [[nodiscard]] ValidationReport validateStartup(const AppConfig& config,
                                                   const DeviceManager& deviceManager,
                                                   OperatingMode mode) const;
};

} // namespace sht
