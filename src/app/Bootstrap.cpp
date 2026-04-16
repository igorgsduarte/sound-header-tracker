#include "app/Bootstrap.h"

#include "app/Config.h"
#include "app/Validation.h"
#ifdef _WIN32
#include "ui/ImGuiAppShell.h"
#endif

#include <cstdio>
#include <filesystem>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace sht {

namespace {

std::string formatValidationReport(const ValidationReport& report) {
    if (report.issues.empty()) {
        return "No validation issues were reported.";
    }

    std::string text;
    for (const auto& issue : report.issues) {
        text += "[";
        text += toString(issue.status);
        text += "] ";
        text += issue.summary;
        text += "\n";
        if (!issue.detail.empty()) {
            text += "  Detail: ";
            text += issue.detail;
            text += "\n";
        }
        if (!issue.remediation.empty()) {
            text += "  Fix: ";
            text += issue.remediation;
            text += "\n";
        }
        text += "\n";
    }
    return text;
}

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

#ifdef _WIN32
void showStartupErrorDialog(const ValidationReport& report) {
    const std::string body =
        "SHT could not start the graphical interface because the configuration is invalid.\n\n" +
        formatValidationReport(report);
    MessageBoxA(nullptr, body.c_str(), "SHT startup failed", MB_OK | MB_ICONERROR);
}
#endif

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
#ifdef _WIN32
        showStartupErrorDialog(configResult.report);
#else
        printValidationReport(configResult.report);
#endif
        return 1;
    }

#ifdef _WIN32
    return runImGuiAppShell(configResult.config, configPath, configResult.report);
#else
    std::fprintf(stderr, "SHT now requires the graphical shell, which is currently implemented for Windows builds.\n");
    if (!configResult.report.issues.empty()) {
        printValidationReport(configResult.report);
    }
    return 1;
#endif
}

void requestBootstrapStop() noexcept {
    // The GUI shell owns shutdown through the native window lifecycle.
}

} // namespace sht
