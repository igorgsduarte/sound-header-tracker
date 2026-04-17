#include "audio/ASIOContext.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
// Registry path where ASIO drivers register themselves.
static constexpr const char* kAsioRegPath = "SOFTWARE\\ASIO";
#endif

namespace sht {

int ASIOContext::enumerate() {
    drivers_.clear();

#ifdef _WIN32
    HKEY hAsio = nullptr;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, kAsioRegPath, 0, KEY_READ, &hAsio) != ERROR_SUCCESS)
        return 0;

    DWORD numSubkeys = 0;
    RegQueryInfoKeyA(hAsio, nullptr, nullptr, nullptr, &numSubkeys,
                     nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);

    for (DWORD i = 0; i < numSubkeys; ++i) {
        char subkeyName[256] = {};
        DWORD nameLen = static_cast<DWORD>(sizeof(subkeyName));
        if (RegEnumKeyExA(hAsio, i, subkeyName, &nameLen,
                          nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS)
            continue;

        HKEY hDriver = nullptr;
        if (RegOpenKeyExA(hAsio, subkeyName, 0, KEY_READ, &hDriver) != ERROR_SUCCESS)
            continue;

        ASIODriverEntry entry;
        entry.name = subkeyName;

        // Read CLSID value
        char clsidBuf[64] = {};
        DWORD clsidLen = static_cast<DWORD>(sizeof(clsidBuf));
        DWORD clsidType = 0;
        if (RegQueryValueExA(hDriver, "CLSID", nullptr, &clsidType,
                             reinterpret_cast<LPBYTE>(clsidBuf), &clsidLen) == ERROR_SUCCESS)
            entry.clsid = clsidBuf;

        RegCloseKey(hDriver);

        // Resolve DLL path via COM InprocServer32
        if (!entry.clsid.empty()) {
            const std::string inprocPath =
                "CLSID\\" + entry.clsid + "\\InprocServer32";
            char dllPathBuf[MAX_PATH] = {};
            DWORD dllPathLen = static_cast<DWORD>(sizeof(dllPathBuf));
            DWORD dllPathType = 0;
            if (RegGetValueA(HKEY_CLASSES_ROOT, inprocPath.c_str(), nullptr,
                             RRF_RT_REG_SZ, &dllPathType,
                             dllPathBuf, &dllPathLen) == ERROR_SUCCESS)
                entry.dllPath = dllPathBuf;
        }

        drivers_.push_back(std::move(entry));
    }

    RegCloseKey(hAsio);
#endif
    return static_cast<int>(drivers_.size());
}

const ASIODriverEntry* ASIOContext::findByName(const std::string& name) const noexcept {
    std::string lower = name;
    for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    for (const auto& d : drivers_) {
        std::string dLower = d.name;
        for (char& c : dLower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (dLower == lower) return &d;
    }
    return nullptr;
}

bool ASIOContext::hasFlexASIO() const noexcept {
    return flexASIODriver() != nullptr;
}

const ASIODriverEntry* ASIOContext::flexASIODriver() const noexcept {
    for (const auto& d : drivers_) {
        if (d.name.find("FlexASIO") != std::string::npos)
            return &d;
    }
    return nullptr;
}

std::string ASIOContext::driverListSummary() const {
    if (drivers_.empty()) return "(no ASIO drivers installed)";
    std::string s;
    for (const auto& d : drivers_) {
        if (!s.empty()) s += ", ";
        s += d.name;
    }
    return s;
}

void ASIOContext::printDrivers() const {
    std::printf("Installed ASIO drivers (%zu):\n", drivers_.size());
    for (const auto& d : drivers_) {
        std::printf("  %-40s  CLSID: %s\n", d.name.c_str(), d.clsid.c_str());
        if (!d.dllPath.empty())
            std::printf("    DLL: %s\n", d.dllPath.c_str());
    }
}

} // namespace sht
