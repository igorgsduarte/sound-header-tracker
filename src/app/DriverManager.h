#pragma once

#include <string>

namespace sht {

// Current installation state of a driver or external component.
enum class DriverInstallState {
    Installed,      // driver is present and ready
    Missing,        // driver not found on this system
    PendingReboot,  // driver installed but a reboot is required to activate
    Unknown,        // state could not be determined (non-Windows or API error)
};

// ─────────────────────────────────────────────────────────────────────────────
// DriverManager
//
// Manages detection and installation of external audio components used by SHT:
//
//   FlexASIO  — the recommended ASIO driver. Provides WASAPI loopback capture
//               and ultra-low latency render. MIT-licensed, bundled with SHT.
//               Replaces the legacy SHTVirtualAudio.sys WDM kernel driver.
//
// All methods are const and safe to call from any thread.
// ─────────────────────────────────────────────────────────────────────────────
class DriverManager {
public:
    // ── FlexASIO ──────────────────────────────────────────────────────────────

    // Registry value name that FlexASIO writes on install.
    static constexpr const char* kFlexASIORegistryKey = "SOFTWARE\\FlexASIO";
    // ASIO driver name as registered under HKLM\SOFTWARE\ASIO.
    static constexpr const char* kFlexASIODriverName  = "FlexASIO";

    // Query whether FlexASIO is installed (registry check).
    [[nodiscard]] DriverInstallState queryFlexASIOState() const noexcept;

    [[nodiscard]] bool isFlexASIOInstalled()     const noexcept;
    [[nodiscard]] bool isFlexASIOPendingReboot() const noexcept;

    // Human-readable description of the FlexASIO state.
    [[nodiscard]] std::string flexASIOStatusDescription() const;

    // Silently install FlexASIO from the given setup exe path.
    // Uses ShellExecuteEx with "runas" (UAC prompt if not elevated).
    // setupExePath should point to FlexASIO-setup.exe.
    // Returns new DriverInstallState after the install attempt.
    [[nodiscard]] DriverInstallState installFlexASIO(
        const std::string& setupExePath) const noexcept;

    // Write a minimal FlexASIO.toml to %USERPROFILE%\FlexASIO.toml enabling
    // WASAPI loopback capture and setting the output device.
    // loopbackRenderDeviceName: base WASAPI render endpoint name used to build
    //   "<name> [Loopback]" in [input].device (empty = keep FlexASIO default input).
    // outputDeviceName: Windows audio render endpoint name for [output].device
    //   (empty = use system default output).
    // Returns true on success.
    [[nodiscard]] bool writeFlexASIOConfig(
        const std::string& loopbackRenderDeviceName,
        const std::string& outputDeviceName,
        int                bufferSizeSamples = 256) const noexcept;

    // ── Legacy (deprecated) ───────────────────────────────────────────────────
    // The SHTVirtualAudio.sys kernel driver is no longer used.
    // These methods are retained for compatibility with existing code that
    // checks the old driver state during migration / uninstall.

    [[deprecated("SHTVirtualAudio.sys is replaced by FlexASIO.")]]
    static constexpr const char* kHardwareId       = "ROOT\\SHTVirtualAudio";
    [[deprecated("SHTVirtualAudio.sys is replaced by FlexASIO.")]]
    static constexpr const char* kVirtualInputName = "SHT Virtual Input";
    [[deprecated("SHTVirtualAudio.sys is replaced by FlexASIO.")]]
    static constexpr const char* kBinauralOutName  = "SHT Binaural Out";

    [[deprecated("Use queryFlexASIOState()")]]
    [[nodiscard]] DriverInstallState queryInstallState()   const noexcept;
    [[deprecated("Use isFlexASIOInstalled()")]]
    [[nodiscard]] bool isInstalled()     const noexcept;
    [[deprecated("Use isFlexASIOPendingReboot()")]]
    [[nodiscard]] bool isPendingReboot() const noexcept;
    [[deprecated("Use flexASIOStatusDescription()")]]
    [[nodiscard]] std::string statusDescription() const;
    [[deprecated("Use installFlexASIO()")]]
    [[nodiscard]] DriverInstallState install(const std::string& infPath) const noexcept;
};

} // namespace sht
