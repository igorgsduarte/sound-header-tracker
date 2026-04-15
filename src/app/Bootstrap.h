#pragma once

#include <string>

namespace sht {

struct BootstrapOptions {
    std::string configPath = "../config/config.json";
    bool validateOnly = false;
    bool describeRuntime = false;
    bool guiFirst = false;
};

int runBootstrap(const BootstrapOptions& options);
void requestBootstrapStop() noexcept;

} // namespace sht
