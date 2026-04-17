#pragma once

#include <string>

namespace sht {

// Current installation state of the SHTVirtualAudio kernel driver.
enum class DriverInstallState {
    Installed,      // driver is present and device is enumerated
    Missing,        // driver not found on this system
    PendingReboot,  // driver installed but a reboot is required to activate
    Unknown,        // state could not be determined (non-Windows or API error)
};

// ─────────────────────────────────────────────────────────────────────────────
// DriverManager
//
// Queries whether the SHTVirtualAudio.sys kernel driver is installed.
// The driver exposes two render endpoints:
//   "SHT Virtual Input"  — 8ch 7.1; games send audio here, SHT reads loopback
//   "SHT Binaural Out"   — 2ch stereo; SHT writes binaural, headphone app reads
//
// Read-only: does NOT install or remove drivers.
// Driver installation is performed by the NSIS installer (pnputil /add-driver).
//
// All methods are const and safe to call from any thread.
// ─────────────────────────────────────────────────────────────────────────────
class DriverManager {
public:
    // Hardware ID registered in SHTVirtualAudio.inf.
    static constexpr const char* kHardwareId       = "ROOT\\SHTVirtualAudio";

    // Friendly name prefixes used by the two virtual endpoints.
    static constexpr const char* kVirtualInputName = "SHT Virtual Input";
    static constexpr const char* kBinauralOutName  = "SHT Binaural Out";

    // Query the current driver installation state.
    // On non-Windows platforms always returns DriverInstallState::Unknown.
    [[nodiscard]] DriverInstallState queryInstallState() const noexcept;

    // Convenience helpers built on queryInstallState().
    [[nodiscard]] bool isInstalled()     const noexcept;
    [[nodiscard]] bool isPendingReboot() const noexcept;

    // Human-readable description of the current state (for diagnostics / UI).
    [[nodiscard]] std::string statusDescription() const;

    // Install the driver from the given .inf file path.
    // Requires elevation: on Windows this launches pnputil via ShellExecuteEx
    // with the "runas" verb, showing a UAC prompt to the user if the process
    // is not already elevated.
    // Returns the new DriverInstallState after the install attempt.
    // Returns Unknown if infPath does not exist or the install fails.
    // On non-Windows platforms always returns Unknown.
    [[nodiscard]] DriverInstallState install(const std::string& infPath) const noexcept;
};

} // namespace sht
