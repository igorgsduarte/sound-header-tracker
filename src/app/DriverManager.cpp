#include "app/DriverManager.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <setupapi.h>
#pragma comment(lib, "setupapi.lib")
#endif

#include <cstring>

namespace sht {

DriverInstallState DriverManager::queryInstallState() const noexcept {
#ifdef _WIN32
    // Enumerate all currently-present devices regardless of class.
    HDEVINFO devInfo = SetupDiGetClassDevsA(
        nullptr,
        nullptr,
        nullptr,
        DIGCF_ALLCLASSES | DIGCF_PRESENT);

    if (devInfo == INVALID_HANDLE_VALUE)
        return DriverInstallState::Unknown;

    bool found = false;

    SP_DEVINFO_DATA devData{};
    devData.cbSize = sizeof(devData);

    for (DWORD idx = 0; !found && SetupDiEnumDeviceInfo(devInfo, idx, &devData); ++idx) {
        // SPDRP_HARDWAREID returns a REG_MULTI_SZ: a list of NUL-terminated
        // strings, terminated by an extra NUL.
        char hwIdBuf[2048] = {};
        DWORD bufSize = 0;
        if (!SetupDiGetDeviceRegistryPropertyA(
                devInfo, &devData, SPDRP_HARDWAREID,
                nullptr,
                reinterpret_cast<PBYTE>(hwIdBuf),
                static_cast<DWORD>(sizeof(hwIdBuf) - 2),
                &bufSize)) {
            continue;
        }

        // Iterate multi-string (each entry ends with '\0'; list ends with '\0\0').
        for (const char* p = hwIdBuf; *p != '\0'; p += std::strlen(p) + 1) {
            if (_stricmp(p, kHardwareId) == 0) {
                found = true;
                break;
            }
        }
    }

    SetupDiDestroyDeviceInfoList(devInfo);

    if (!found)
        return DriverInstallState::Missing;

    // Check for pending-reboot flag (CONFIGFLAG bit 0x14 means needs reboot).
    // Re-query the specific device to read its config flags.
    devInfo = SetupDiGetClassDevsA(nullptr, nullptr, nullptr,
                                    DIGCF_ALLCLASSES | DIGCF_PRESENT);
    if (devInfo == INVALID_HANDLE_VALUE)
        return DriverInstallState::Installed; // found but cannot check reboot flag

    devData.cbSize = sizeof(devData);
    for (DWORD idx = 0; SetupDiEnumDeviceInfo(devInfo, idx, &devData); ++idx) {
        char hwIdBuf[2048] = {};
        DWORD bufSize = 0;
        bool match = false;
        if (SetupDiGetDeviceRegistryPropertyA(devInfo, &devData, SPDRP_HARDWAREID,
                nullptr, reinterpret_cast<PBYTE>(hwIdBuf),
                static_cast<DWORD>(sizeof(hwIdBuf) - 2), &bufSize)) {
            for (const char* p = hwIdBuf; *p; p += std::strlen(p) + 1) {
                if (_stricmp(p, kHardwareId) == 0) { match = true; break; }
            }
        }
        if (!match) continue;

        DWORD configFlags = 0;
        DWORD dataSize = sizeof(configFlags);
        if (SetupDiGetDeviceRegistryPropertyA(devInfo, &devData, SPDRP_CONFIGFLAGS,
                nullptr, reinterpret_cast<PBYTE>(&configFlags), dataSize, &dataSize)) {
            // CONFIGFLAG_REINSTALL (0x20) or CONFIGFLAG_NEEDS_FORCED_CONFIG (0x4)
            // indicate a pending operation; checking the common reboot-needed bits.
            if (configFlags & 0x14) {
                SetupDiDestroyDeviceInfoList(devInfo);
                return DriverInstallState::PendingReboot;
            }
        }
        break;
    }

    SetupDiDestroyDeviceInfoList(devInfo);
    return DriverInstallState::Installed;

#else
    return DriverInstallState::Unknown;
#endif
}

bool DriverManager::isInstalled() const noexcept {
    return queryInstallState() == DriverInstallState::Installed;
}

bool DriverManager::isPendingReboot() const noexcept {
    return queryInstallState() == DriverInstallState::PendingReboot;
}

std::string DriverManager::statusDescription() const {
    switch (queryInstallState()) {
        case DriverInstallState::Installed:
            return "SHT Virtual Audio driver is installed and ready.";
        case DriverInstallState::Missing:
            return "SHT Virtual Audio driver is not installed.";
        case DriverInstallState::PendingReboot:
            return "SHT Virtual Audio driver installed — reboot required to activate.";
        case DriverInstallState::Unknown:
        default:
            return "SHT Virtual Audio driver status unknown.";
    }
}

DriverInstallState DriverManager::install(const std::string& infPath) const noexcept {
#ifdef _WIN32
    if (infPath.empty()) return DriverInstallState::Unknown;

    if (GetFileAttributesA(infPath.c_str()) == INVALID_FILE_ATTRIBUTES)
        return DriverInstallState::Unknown;

    const std::string params = "/add-driver \"" + infPath + "\" /install";

    SHELLEXECUTEINFOA sei{};
    sei.cbSize       = sizeof(sei);
    sei.fMask        = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb       = "runas";
    sei.lpFile       = "pnputil.exe";
    sei.lpParameters = params.c_str();
    sei.nShow        = SW_HIDE;

    if (!ShellExecuteExA(&sei) || !sei.hProcess)
        return DriverInstallState::Unknown;

    // Wait up to 120 s for pnputil to finish (UAC + INF copy + device creation).
    WaitForSingleObject(sei.hProcess, 120000);

    DWORD exitCode = 1;
    GetExitCodeProcess(sei.hProcess, &exitCode);
    CloseHandle(sei.hProcess);

    // pnputil exit codes: 0 = success, 3010 = success but reboot required.
    if (exitCode == 3010) return DriverInstallState::PendingReboot;
    if (exitCode != 0)    return DriverInstallState::Unknown;

    return queryInstallState();
#else
    return DriverInstallState::Unknown;
#endif
}

} // namespace sht
