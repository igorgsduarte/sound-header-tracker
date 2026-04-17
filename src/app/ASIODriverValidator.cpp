#include "app/ASIODriverValidator.h"
#include "audio/ASIOContext.h"

#include <algorithm>
#include <cctype>

namespace sht {

namespace {

ValidationIssue makeAsioIssue(std::string code,
                               std::string summary,
                               std::string detail,
                               std::string remediation,
                               ValidationStatus status,
                               ValidationSeverity severity) {
    ValidationIssue i;
    i.code        = std::move(code);
    i.component   = "asio-driver";
    i.status      = status;
    i.severity    = severity;
    i.summary     = std::move(summary);
    i.detail      = std::move(detail);
    i.remediation = std::move(remediation);
    return i;
}

} // namespace

bool ASIODriverValidator::hasAnyASIODriver() noexcept {
    ASIOContext ctx;
    return ctx.enumerate() > 0;
}

bool ASIODriverValidator::hasFlexASIO() noexcept {
    ASIOContext ctx;
    ctx.enumerate();
    return ctx.hasFlexASIO();
}

ValidationReport ASIODriverValidator::validate(const std::string& driverName) const {
    ValidationReport report;

    ASIOContext ctx;
    ctx.enumerate();

    if (!ctx.hasAnyDriver()) {
        report.add(makeAsioIssue(
            "asio.no-driver",
            "No ASIO driver installed.",
            "Games mode requires an ASIO driver for ultra-low latency audio capture "
            "and playback. No ASIO driver was found in the Windows registry.",
            "Install FlexASIO (bundled with SHT) via the setup wizard, or run the "
            "SHT installer to install it automatically.",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    if (!driverName.empty()) {
        const ASIODriverEntry* entry = ctx.findByName(driverName);
        if (!entry) {
            report.add(makeAsioIssue(
                "asio.driver-not-found",
                "Configured ASIO driver not found: '" + driverName + "'.",
                "The ASIO registry lists: " + ctx.driverListSummary() + ".",
                "Install '" + driverName + "' or select one of the available drivers "
                "in SHT settings.",
                ValidationStatus::Failed, ValidationSeverity::Error));
            return report;
        }
        if (entry->dllPath.empty()) {
            report.add(makeAsioIssue(
                "asio.driver-dll-missing",
                "ASIO driver '" + driverName + "' DLL not found.",
                "The driver is registered but its DLL path is empty or the file is missing.",
                "Reinstall '" + driverName + "' to restore the driver DLL.",
                ValidationStatus::Failed, ValidationSeverity::Error));
            return report;
        }
    }

    // Prefer FlexASIO: warn if it's not present but another driver is.
    if (!ctx.hasFlexASIO() && driverName.empty()) {
        report.add(makeAsioIssue(
            "asio.flexasio-not-found",
            "FlexASIO is not installed.",
            "SHT recommends FlexASIO for WASAPI loopback capture (games/music routing). "
            "Available drivers: " + ctx.driverListSummary() + ". "
            "These may work for output but may not support loopback input.",
            "Install FlexASIO via the SHT setup wizard or from "
            "https://github.com/dechamps/FlexASIO/releases",
            ValidationStatus::Warning, ValidationSeverity::Warning));
    }

    if (report.issues.empty()) {
        const std::string which = driverName.empty()
            ? ctx.driverListSummary() : driverName;
        report.add(makeAsioIssue(
            "asio.ok",
            "ASIO driver ready: " + which + ".",
            "Driver present and registered. " + ctx.driverListSummary(),
            "",
            ValidationStatus::Passed, ValidationSeverity::Info));
    }

    return report;
}

ValidationReport ASIODriverValidator::validateDeviceManager(
    const DeviceManager& dm,
    const std::string&   driverName) const {

    ValidationReport report;

    for (const auto& d : dm.devices()) {
        if (d.backend != DeviceBackend::ASIO) continue;
        if (!driverName.empty() && d.asioDriverName != driverName) continue;

        report.add(makeAsioIssue(
            "asio.device-ok",
            "ASIO device found: " + d.name + ".",
            "Device index " + std::to_string(d.index) + ", driver: " + d.asioDriverName,
            "",
            ValidationStatus::Passed, ValidationSeverity::Info));
        return report;
    }

    report.add(makeAsioIssue(
        "asio.device-not-enumerated",
        "ASIO device not found in device list.",
        driverName.empty()
            ? "No ASIO devices appear in the device manager."
            : "Driver '" + driverName + "' not in device manager.",
        "Run DeviceManager::refreshASIO() before validation, or install FlexASIO.",
        ValidationStatus::Failed, ValidationSeverity::Error));
    return report;
}

} // namespace sht
