#include "app/DriverManager.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <setupapi.h>
#pragma comment(lib, "setupapi.lib")
#endif

#include <cstdio>
#include <cstring>
#include <string>

namespace sht {

namespace {

std::string tomlEscape(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 8);
    for (char ch : value) {
        if (ch == '\\' || ch == '"') out.push_back('\\');
        out.push_back(ch);
    }
    return out;
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────
// FlexASIO
// ─────────────────────────────────────────────────────────────────────────────

DriverInstallState DriverManager::queryFlexASIOState() const noexcept {
#ifdef _WIN32
    // FlexASIO registers under HKLM\SOFTWARE\ASIO\FlexASIO when installed.
    HKEY hKey = nullptr;
    const std::string regPath = std::string("SOFTWARE\\ASIO\\") + kFlexASIODriverName;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, regPath.c_str(),
                      0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        // Also check the top-level FlexASIO key set by the NSIS installer.
        if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, kFlexASIORegistryKey,
                          0, KEY_READ, &hKey) != ERROR_SUCCESS)
            return DriverInstallState::Missing;
    }
    RegCloseKey(hKey);
    return DriverInstallState::Installed;
#else
    return DriverInstallState::Unknown;
#endif
}

bool DriverManager::isFlexASIOInstalled() const noexcept {
    return queryFlexASIOState() == DriverInstallState::Installed;
}

bool DriverManager::isFlexASIOPendingReboot() const noexcept {
    return queryFlexASIOState() == DriverInstallState::PendingReboot;
}

std::string DriverManager::flexASIOStatusDescription() const {
    switch (queryFlexASIOState()) {
        case DriverInstallState::Installed:
            return "FlexASIO is installed and ready.";
        case DriverInstallState::Missing:
            return "FlexASIO is not installed. Install it via the SHT setup wizard.";
        case DriverInstallState::PendingReboot:
            return "FlexASIO installed — reboot required to activate.";
        case DriverInstallState::Unknown:
        default:
            return "FlexASIO status unknown.";
    }
}

DriverInstallState DriverManager::installFlexASIO(
    const std::string& setupExePath) const noexcept {
#ifdef _WIN32
    if (setupExePath.empty()) return DriverInstallState::Unknown;
    if (GetFileAttributesA(setupExePath.c_str()) == INVALID_FILE_ATTRIBUTES)
        return DriverInstallState::Unknown;

    // Silent NSIS install: /S flag suppresses the installer UI.
    SHELLEXECUTEINFOA sei{};
    sei.cbSize       = sizeof(sei);
    sei.fMask        = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb       = "runas";
    sei.lpFile       = setupExePath.c_str();
    sei.lpParameters = "/S";
    sei.nShow        = SW_HIDE;

    if (!ShellExecuteExA(&sei) || !sei.hProcess)
        return DriverInstallState::Unknown;

    WaitForSingleObject(sei.hProcess, 120000);
    DWORD exitCode = 1;
    GetExitCodeProcess(sei.hProcess, &exitCode);
    CloseHandle(sei.hProcess);

    if (exitCode != 0) return DriverInstallState::Unknown;
    return queryFlexASIOState();
#else
    return DriverInstallState::Unknown;
#endif
}

bool DriverManager::writeFlexASIOConfig(
    const std::string& loopbackRenderDeviceName,
    const std::string& outputDeviceName,
    int                bufferSizeSamples) const noexcept {
#ifdef _WIN32
    char userProfilePath[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathA(nullptr, CSIDL_PROFILE, nullptr, 0, userProfilePath)))
        return false;

    const std::string configPath = std::string(userProfilePath) + "\\FlexASIO.toml";

    FILE* f = nullptr;
    if (fopen_s(&f, configPath.c_str(), "w") != 0 || !f) return false;

    // WASAPI shared-mode streams require a minimum period of ~10 ms.
    // At 48 kHz that is 480 samples; use 512 as a safe round-number floor.
    // Values below this cause FlexASIO to fail during driver init.
    constexpr int kMinFlexASIOBuffer = 512;
    const int clampedBuffer = (bufferSizeSamples < kMinFlexASIOBuffer)
                              ? kMinFlexASIOBuffer : bufferSizeSamples;

    const std::string loopbackInputName =
        loopbackRenderDeviceName.empty() ? std::string{} : (loopbackRenderDeviceName + " [Loopback]");

    // Write backend and loopback input section.
    std::fprintf(f,
        "# FlexASIO configuration written by SHT\n"
        "# See https://github.com/dechamps/FlexASIO for documentation.\n\n"
        "backend = \"Windows WASAPI\"\n"
        "bufferSizeSamples = %d\n\n"
        "[input]\n"
        "# Loopback capture from the selected output endpoint.\n",
        clampedBuffer);

    if (!loopbackInputName.empty()) {
        const std::string escapedLoopback = tomlEscape(loopbackInputName);
        std::fprintf(f, "device = \"%s\"\n\n", escapedLoopback.c_str());
    } else {
        std::fprintf(f,
            "# Output device is system default; FlexASIO input default is used.\n\n");
    }

    std::fprintf(f, "[output]\n");

    if (!outputDeviceName.empty()) {
        // Direct output to the user-selected headphone device.
        const std::string escapedOutput = tomlEscape(outputDeviceName);
        std::fprintf(f, "device = \"%s\"\n", escapedOutput.c_str());
    }
    // When outputDeviceName is empty, no 'device' key → FlexASIO uses system default output.

    std::fclose(f);
    return true;
#else
    return false;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
// Legacy shims — delegate to FlexASIO equivalents
// ─────────────────────────────────────────────────────────────────────────────

DriverInstallState DriverManager::queryInstallState() const noexcept {
    return queryFlexASIOState();
}

bool DriverManager::isInstalled() const noexcept {
    return isFlexASIOInstalled();
}

bool DriverManager::isPendingReboot() const noexcept {
    return isFlexASIOPendingReboot();
}

std::string DriverManager::statusDescription() const {
    return flexASIOStatusDescription();
}

DriverInstallState DriverManager::install(const std::string& /*infPath*/) const noexcept {
    // Deprecated: SHTVirtualAudio.sys installation via pnputil is no longer supported.
    // Use installFlexASIO() instead.
    return DriverInstallState::Unknown;
}

} // namespace sht
