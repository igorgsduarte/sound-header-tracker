#include "app/Bootstrap.h"

#include "app/Config.h"
#include "app/Validation.h"
#include "ui/QtQmlAppShell.h"

#include <cstdio>
#include <filesystem>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace sht {

namespace {

std::filesystem::path moduleDirectory() {
#ifdef _WIN32
    char buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        return std::filesystem::current_path();
    }
    return std::filesystem::path(std::string(buffer, length)).parent_path();
#else
    return std::filesystem::current_path();
#endif
}

std::string toPreferredString(const std::filesystem::path& path) {
    return path.lexically_normal().make_preferred().string();
}

std::string resolveConfigPath(const std::string& explicitPath) {
    if (!explicitPath.empty()) {
        return explicitPath;
    }

    namespace fs = std::filesystem;
    const fs::path cwd = fs::current_path();
    const fs::path exeDir = moduleDirectory();

    const fs::path candidates[] = {
        cwd / "config" / "config.json",
        cwd / ".." / "config" / "config.json",
        exeDir / "config" / "config.json",
        exeDir / ".." / "config" / "config.json",
        exeDir / ".." / ".." / "config" / "config.json",
        exeDir / ".." / ".." / ".." / "config" / "config.json",
    };

    for (const auto& candidate : candidates) {
        std::error_code ec;
        if (fs::exists(candidate, ec) && !ec) {
            return toPreferredString(candidate);
        }
    }

    for (const auto& candidate : candidates) {
        std::error_code ec;
        if (fs::exists(candidate.parent_path(), ec) && !ec) {
            return toPreferredString(candidate);
        }
    }

    return toPreferredString(cwd / "config" / "config.json");
}

} // namespace

int runBootstrap(const BootstrapOptions& options) {
    const std::string configPath = resolveConfigPath(options.configPath);
    const ConfigLoadResult configResult = loadAppConfig(configPath);
    if (configResult.report.hasBlockingIssues()) {
        printValidationReport(configResult.report);
        return 1;
    }

    return runQtQmlAppShell(configResult.config, configPath, configResult.report);
}

void requestBootstrapStop() noexcept {
    // The GUI shell owns shutdown through the native window lifecycle.
}

} // namespace sht
