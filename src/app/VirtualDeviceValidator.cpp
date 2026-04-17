#include "app/VirtualDeviceValidator.h"

#include <algorithm>
#include <cctype>
#include <string>

namespace sht {

namespace {

ValidationIssue makeVdIssue(std::string code,
                             std::string summary,
                             std::string detail,
                             std::string remediation,
                             ValidationStatus status,
                             ValidationSeverity severity) {
    ValidationIssue i;
    i.code        = std::move(code);
    i.component   = "virtual-device";
    i.status      = status;
    i.severity    = severity;
    i.summary     = std::move(summary);
    i.detail      = std::move(detail);
    i.remediation = std::move(remediation);
    return i;
}

} // namespace

// Known virtual audio cable product name fragments (case-sensitive, substring match).
// SHT's own driver takes priority; third-party cables remain as fallbacks.
static constexpr const char* kVirtualPatterns[] = {
    "SHT Virtual Input",   // SHTVirtualAudio.sys — preferred (bundled driver)
    "SHT Virtual",         // any other SHT virtual endpoint
    "VB-Audio",
    "CABLE Input",
    "CABLE Output",
    "Virtual Audio Cable",
    "Voicemeeter",
    "BlackHole",
};

bool VirtualDeviceValidator::isVirtualByName(const std::string& name) noexcept {
    for (const auto* pat : kVirtualPatterns) {
        if (name.find(pat) != std::string::npos)
            return true;
    }
    return false;
}

const AudioDeviceInfo* VirtualDeviceValidator::findVirtualDevice(
    const DeviceManager& deviceManager) const {
    for (const auto& d : deviceManager.devices()) {
        if (d.maxInputChannels >= kRequiredChannels && isVirtualByName(d.name))
            return &d;
    }
    return nullptr;
}

ValidationReport VirtualDeviceValidator::validate(const DeviceManager& deviceManager,
                                                   int configuredInputIndex) const {
    ValidationReport report;

    // ── Detect any virtual device by name ────────────────────────────────────
    const AudioDeviceInfo* virtualDev = findVirtualDevice(deviceManager);
    if (!virtualDev) {
        // Fallback: check if the configured device has 8ch even without a
        // recognisable name — power users may have renamed the device.
        if (configuredInputIndex >= 0) {
            for (const auto& d : deviceManager.devices()) {
                if (d.index == configuredInputIndex &&
                    d.maxInputChannels >= kRequiredChannels) {
                    report.add(makeVdIssue(
                        "vd.unnamed-8ch",
                        "Selected input device has 8 channels but is not a recognised "
                        "virtual cable.",
                        "Device: '" + d.name + "'.",
                        "Verify this is a virtual loopback device that captures game audio.",
                        ValidationStatus::Warning, ValidationSeverity::Warning));
                    return report;
                }
            }
        }

        report.add(makeVdIssue(
            "vd.not-found",
            "No virtual audio cable detected.",
            "Games mode requires an 8-channel virtual input device to intercept "
            "the game's 7.1 output.  None of the recognised patterns ("
            "SHT Virtual Input, VB-Audio, CABLE Input, Virtual Audio Cable, Voicemeeter, BlackHole) "
            "were found in the device list.",
            "Run the SHT installer to install the bundled SHT Virtual Audio driver, "
            "or install VB-Audio Virtual Cable (Windows) / BlackHole 16ch (macOS) "
            "and set the game's audio output to that device.",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    // ── Channel count ─────────────────────────────────────────────────────────
    if (virtualDev->maxInputChannels < kRequiredChannels) {
        report.add(makeVdIssue(
            "vd.insufficient-channels",
            "Virtual device found but has fewer than 8 input channels.",
            "Device '" + virtualDev->name + "' reports " +
                std::to_string(virtualDev->maxInputChannels) + " input channels; " +
                std::to_string(kRequiredChannels) + " are required for 7.1 Games mode.",
            "Use a virtual cable variant that supports 8 channels "
            "(e.g. BlackHole 16ch or VB-Audio Hi-Fi Cable).",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    // ── Selection mismatch warning ────────────────────────────────────────────
    // If a virtual device is present but the user has selected a different
    // input device, warn them.
    if (configuredInputIndex >= 0 && virtualDev->index != configuredInputIndex) {
        for (const auto& d : deviceManager.devices()) {
            if (d.index == configuredInputIndex) {
                report.add(makeVdIssue(
                    "vd.selection-mismatch",
                    "A virtual audio cable is present but is not the selected input.",
                    "Virtual device: '" + virtualDev->name +
                        "', selected: '" + d.name + "'.",
                    "Switch the input device to the virtual cable to capture game audio.",
                    ValidationStatus::Warning, ValidationSeverity::Warning));
                break;
            }
        }
    }

    if (report.issues.empty()) {
        // All good — add a passing entry so the GUI can show a green tick.
        report.add(makeVdIssue(
            "vd.ok",
            "Virtual audio cable detected and ready.",
            "Device: '" + virtualDev->name + "' (" +
                std::to_string(virtualDev->maxInputChannels) + " ch).",
            "",
            ValidationStatus::Passed, ValidationSeverity::Info));
    }

    return report;
}

} // namespace sht
