#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// ASIOContext — enumerates installed ASIO drivers from the Windows registry
// and provides helpers for COM-based ASIO driver instantiation.
//
// Windows-only. On other platforms all methods are no-ops / return false.
// ─────────────────────────────────────────────────────────────────────────────

#include <string>
#include <vector>

namespace sht {

struct ASIODriverEntry {
    std::string name;    // driver name (registry key name under HKLM\SOFTWARE\ASIO)
    std::string clsid;   // COM class ID string, e.g. "{xxxxxxxx-xxxx-...}"
    std::string dllPath; // path to the ASIO DLL (from InprocServer32 key)
};

// ─────────────────────────────────────────────────────────────────────────────
// ASIOContext
//
// Lifecycle: construct → enumerate() → use drivers → destroy.
// Thread-safe for read operations after enumerate() completes.
// ─────────────────────────────────────────────────────────────────────────────
class ASIOContext {
public:
    ASIOContext() = default;
    ~ASIOContext() = default;

    // Enumerate all ASIO drivers installed in HKLM\SOFTWARE\ASIO.
    // Returns the number of drivers found (0 if none or non-Windows).
    int enumerate();

    [[nodiscard]] const std::vector<ASIODriverEntry>& drivers() const noexcept {
        return drivers_;
    }

    // Return the driver entry matching 'name' (exact, case-insensitive),
    // or nullptr if not found.
    [[nodiscard]] const ASIODriverEntry* findByName(const std::string& name) const noexcept;

    // Check whether any ASIO driver is installed on this system.
    [[nodiscard]] bool hasAnyDriver() const noexcept { return !drivers_.empty(); }

    // Check whether FlexASIO is installed (name contains "FlexASIO").
    [[nodiscard]] bool hasFlexASIO() const noexcept;

    // Retrieve the FlexASIO driver entry, or nullptr.
    [[nodiscard]] const ASIODriverEntry* flexASIODriver() const noexcept;

    // Return a human-readable summary of installed drivers (for diagnostics/UI).
    [[nodiscard]] std::string driverListSummary() const;

    // Print all enumerated drivers to stdout.
    void printDrivers() const;

private:
    std::vector<ASIODriverEntry> drivers_;
};

} // namespace sht
