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

// SHT Virtual Audio driver endpoint name fragments (case-sensitive, substring match).
// Only the bundled SHT driver is recognised — third-party cables are no longer supported.
static constexpr const char* kSHTVirtualPatterns[] = {
    "SHT Virtual Input",   // SHTVirtualAudio.sys render endpoint (loopback capture)
    "SHT Virtual",         // any other SHT virtual endpoint
};

bool VirtualDeviceValidator::isVirtualByName(const std::string& name) noexcept {
    for (const auto* pat : kSHTVirtualPatterns) {
        if (name.find(pat) != std::string::npos)
            return true;
    }
    return false;
}

const AudioDeviceInfo* VirtualDeviceValidator::findVirtualDevice(
    const DeviceManager& deviceManager) const {
    for (const auto& d : deviceManager.devices()) {
#ifdef _WIN32
        // "SHT Virtual Input" is a render endpoint — check maxOutputChannels for loopback.
        const int effectiveCh = d.isRenderEndpoint ? d.maxOutputChannels : d.maxInputChannels;
#else
        const int effectiveCh = d.maxInputChannels;
#endif
        if (effectiveCh >= kRequiredChannels && isVirtualByName(d.name))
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
            "SHT Virtual Audio driver not detected.",
            "Games mode requires the SHT Virtual Input device (8-channel render endpoint) "
            "to be present in the WASAPI device list.  It was not found.",
            "Run the SHT installer to install the bundled SHT Virtual Audio driver "
            "(shtvaudio.sys).  The installer creates 'SHT Virtual Input' and "
            "'SHT Binaural Out' endpoints automatically.",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    // ── Channel count ─────────────────────────────────────────────────────────
#ifdef _WIN32
    const int effectiveCh = virtualDev->isRenderEndpoint
                                ? virtualDev->maxOutputChannels
                                : virtualDev->maxInputChannels;
#else
    const int effectiveCh = virtualDev->maxInputChannels;
#endif
    if (effectiveCh < kRequiredChannels) {
        report.add(makeVdIssue(
            "vd.insufficient-channels",
            "SHT Virtual Input found but reports fewer than 8 channels.",
            "Device '" + virtualDev->name + "' reports " +
                std::to_string(effectiveCh) + " channels; " +
                std::to_string(kRequiredChannels) + " are required for 7.1 Games mode.",
            "Reinstall the SHT Virtual Audio driver to restore the correct 8-channel format.",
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
                    "SHT Virtual Input is present but is not the selected input.",
                    "Virtual device: '" + virtualDev->name +
                        "', selected: '" + d.name + "'.",
                    "Switch the input device to 'SHT Virtual Input' to capture game audio.",
                    ValidationStatus::Warning, ValidationSeverity::Warning));
                break;
            }
        }
    }

    if (report.issues.empty()) {
        // All good — add a passing entry so the GUI can show a green tick.
        report.add(makeVdIssue(
            "vd.ok",
            "SHT Virtual Input detected and ready.",
            "Device: '" + virtualDev->name + "' (" +
                std::to_string(effectiveCh) + " ch).",
            "",
            ValidationStatus::Passed, ValidationSeverity::Info));
    }

    return report;
}

} // namespace sht
