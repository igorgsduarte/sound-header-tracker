#pragma once

#include <string>

namespace sht {

struct BootstrapOptions {
    std::string configPath;
};

int runBootstrap(const BootstrapOptions& options);
void requestBootstrapStop() noexcept;

} // namespace sht
