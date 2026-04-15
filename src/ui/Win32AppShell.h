#pragma once

#include "app/Config.h"
#include "app/Validation.h"

#include <string>

namespace sht {

int runWin32AppShell(AppConfig config,
                     std::string configPath,
                     ValidationReport startupReport);

} // namespace sht
