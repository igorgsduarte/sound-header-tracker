#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// ASIODriverValidator — validates that a working ASIO driver is present and
// properly selected for the active pipeline.
//
// Used by the setup wizard and the Games/Music mode readiness checks to guide
// the user through ASIO driver installation (FlexASIO) when needed.
// ─────────────────────────────────────────────────────────────────────────────

#include "app/Validation.h"
#include "audio/ASIOContext.h"
#include "audio/DeviceManager.h"

namespace sht {

class ASIODriverValidator {
public:
    // Returns true if at least one ASIO driver is present on the system.
    [[nodiscard]] static bool hasAnyASIODriver() noexcept;

    // Returns true if FlexASIO is installed.
    [[nodiscard]] static bool hasFlexASIO() noexcept;

    // Validate ASIO readiness for the given driver name.
    // If driverName is empty, any installed ASIO driver is accepted.
    [[nodiscard]] ValidationReport validate(const std::string& driverName) const;

    // Validate that an ASIO device is available in the device manager.
    [[nodiscard]] ValidationReport validateDeviceManager(
        const DeviceManager& dm,
        const std::string&   driverName) const;

    // Validate that the selected ASIO COM driver can be instantiated and queried
    // for an IASIO-compatible interface.
    [[nodiscard]] ValidationReport validateInstantiation(
        const std::string& driverName) const;
};

} // namespace sht
