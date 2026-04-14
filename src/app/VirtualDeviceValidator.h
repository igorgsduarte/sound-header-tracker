#pragma once

#include "app/Config.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"

#include <functional>
#include <string>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// VirtualDeviceValidator (F4-G4)
//
// Detects a virtual audio cable by name-pattern matching and verifies that it
// exposes the minimum channel count required for 7.1 Games mode.
// Returns a ValidationReport so results can be composed with other validators.
// ─────────────────────────────────────────────────────────────────────────────
class VirtualDeviceValidator {
public:
    // The minimum input channel count we need from the virtual device.
    static constexpr int kRequiredChannels = 8;

    [[nodiscard]] ValidationReport validate(const DeviceManager& deviceManager,
                                             int                  configuredInputIndex = -1) const;

    // Returns the first matching virtual device, or nullptr.
    [[nodiscard]] const AudioDeviceInfo* findVirtualDevice(
        const DeviceManager& deviceManager) const;

private:
    // Returns true if the device name looks like a virtual audio cable.
    [[nodiscard]] static bool isVirtualByName(const std::string& name) noexcept;
};

} // namespace sht
