#pragma once

#include "app/Config.h"
#include "app/Validation.h"

#include "audio/DeviceManager.h"

namespace usa {

class DependencyValidator {
public:
    [[nodiscard]] ValidationReport validateStartup(const AppConfig& config,
                                                   const DeviceManager& deviceManager) const;
};

} // namespace usa
