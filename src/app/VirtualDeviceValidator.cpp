#include "app/VirtualDeviceValidator.h"

#include "audio/ASIOContext.h"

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

// Legacy WASAPI virtual cable patterns — accepted as a fallback when no ASIO
// driver is present.  FlexASIO (ASIO) is always preferred.
static constexpr const char* kLegacyVirtualPatterns[] = {
    "SHT Virtual Input", "SHT Virtual",
    "VB-Audio", "CABLE Input", "Virtual Audio Cable",
    "Voicemeeter", "BlackHole",
};

bool VirtualDeviceValidator::isVirtualByName(const std::string& name) noexcept {
    for (const auto* pat : kLegacyVirtualPatterns) {
        if (name.find(pat) != std::string::npos)
            return true;
    }
    return false;
}

const AudioDeviceInfo* VirtualDeviceValidator::findVirtualDevice(
    const DeviceManager& deviceManager) const {
    for (const auto& d : deviceManager.devices()) {
#ifdef _WIN32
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

    // ── ASIO path (preferred) ────────────────────────────────────────────────
    // FlexASIO with WASAPI loopback replaces the virtual audio cable entirely.
    // If any ASIO driver is present we consider the capture requirement met.
    ASIOContext asioCtx;
    asioCtx.enumerate();
    if (asioCtx.hasAnyDriver()) {
        if (asioCtx.hasFlexASIO()) {
            report.add(makeVdIssue(
                "vd.asio-flexasio-ok",
                "FlexASIO (ASIO) detected — WASAPI loopback capture ready.",
                "FlexASIO provides ultra-low-latency ASIO I/O with WASAPI loopback input. "
                "No virtual audio cable required.",
                "",
                ValidationStatus::Passed, ValidationSeverity::Info));
        } else {
            report.add(makeVdIssue(
                "vd.asio-other-ok",
                "ASIO driver detected: " + asioCtx.driverListSummary(),
                "An ASIO driver is present. For automatic game audio loopback, "
                "install FlexASIO (bundled with SHT) to enable WASAPI loopback capture.",
                "Install FlexASIO via the SHT setup wizard for best results.",
                ValidationStatus::Warning, ValidationSeverity::Warning));
        }
        return report;
    }

    // ── WASAPI fallback: named virtual device ────────────────────────────────
    const AudioDeviceInfo* virtualDev = findVirtualDevice(deviceManager);
    if (!virtualDev) {
        if (configuredInputIndex >= 0) {
            for (const auto& d : deviceManager.devices()) {
                if (d.index == configuredInputIndex &&
                    d.maxInputChannels >= kRequiredChannels) {
                    report.add(makeVdIssue(
                        "vd.unnamed-8ch",
                        "Selected input device has 8 channels but is not a recognised "
                        "ASIO driver or virtual cable.",
                        "Device: '" + d.name + "'.",
                        "Install FlexASIO for automatic game audio loopback, or verify "
                        "this is a virtual loopback device.",
                        ValidationStatus::Warning, ValidationSeverity::Warning));
                    return report;
                }
            }
        }

        report.add(makeVdIssue(
            "vd.not-found",
            "No ASIO driver or virtual audio cable detected.",
            "Games mode requires either FlexASIO (ASIO loopback) or a virtual audio cable "
            "to capture game/music audio.",
            "Install FlexASIO via the SHT setup wizard for ultra-low-latency "
            "automatic game audio capture. Alternatively, install VB-Audio Cable "
            "or BlackHole 16ch as a virtual audio cable.",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    // ── Channel count check for legacy virtual device ─────────────────────────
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
            "Virtual cable found but reports fewer than 8 channels.",
            "Device '" + virtualDev->name + "' reports " +
                std::to_string(effectiveCh) + " channels; " +
                std::to_string(kRequiredChannels) + " are required for 7.1 Games mode.",
            "Install FlexASIO for ASIO loopback, or reinstall your virtual audio cable "
            "with at least 8 channels.",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    // ── Selection mismatch warning ────────────────────────────────────────────
    if (configuredInputIndex >= 0 && virtualDev->index != configuredInputIndex) {
        for (const auto& d : deviceManager.devices()) {
            if (d.index == configuredInputIndex) {
                report.add(makeVdIssue(
                    "vd.selection-mismatch",
                    "Virtual audio cable is present but is not the selected input.",
                    "Virtual device: '" + virtualDev->name +
                        "', selected: '" + d.name + "'.",
                    "Switch the input device to '" + virtualDev->name +
                        "' to capture game audio.",
                    ValidationStatus::Warning, ValidationSeverity::Warning));
                break;
            }
        }
    }

    if (report.issues.empty()) {
        report.add(makeVdIssue(
            "vd.ok",
            "Virtual audio cable detected and ready.",
            "Device: '" + virtualDev->name + "' (" +
                std::to_string(effectiveCh) + " ch). "
                "Consider installing FlexASIO for lower latency.",
            "",
            ValidationStatus::Passed, ValidationSeverity::Info));
    }

    return report;
}

} // namespace sht
