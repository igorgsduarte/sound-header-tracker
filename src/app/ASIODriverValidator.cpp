#include "app/ASIODriverValidator.h"
#include "audio/ASIOContext.h"

#include <algorithm>
#include <cctype>
#include <sstream>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#endif

#ifdef SHT_HAS_ASIO
#include "asio_iface.h"
#endif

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

std::string hrHex(long hr) {
    std::ostringstream oss;
    oss << "0x" << std::hex << std::uppercase << static_cast<unsigned>(hr);
    return oss.str();
}

#ifdef SHT_HAS_ASIO
constexpr GUID kIIDIASIOLegacy = {
    0x47D6D9D4, 0xE949, 0x11D1, {0x86, 0xBA, 0x00, 0x60, 0x08, 0xCA, 0xAA, 0x53}
};

bool queryIASIO(IUnknown* unk, const CLSID& clsid, long& outHr, std::string& outIidLabel) {
    using namespace asio_iface;
    struct Candidate {
        const GUID* iid;
        const char* label;
    };
    const Candidate candidates[] = {
        {&IID_IASIO, "IID_IASIO(8D538BD5...)"},
        {&kIIDIASIOLegacy, "IID_IASIO(47D6D9D4...)"},
        {&clsid, "CLSID-as-IID"},
    };

    outHr = E_NOINTERFACE;
    outIidLabel.clear();
    for (const auto& c : candidates) {
        void* ptr = nullptr;
        const HRESULT hr = unk->QueryInterface(*c.iid, &ptr);
        if (SUCCEEDED(hr) && ptr) {
            outIidLabel = c.label;
            static_cast<asio_iface::IASIO*>(ptr)->Release();
            outHr = hr;
            return true;
        }
        outHr = hr;
    }
    return false;
}
#endif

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

ValidationReport ASIODriverValidator::validateInstantiation(
    const std::string& driverName) const {
    ValidationReport report;

#ifndef _WIN32
    report.add(makeAsioIssue(
        "asio.instantiation.not-supported",
        "ASIO instantiation probe is only available on Windows.",
        "Current platform does not support ASIO COM probing.",
        "Use WASAPI on non-Windows platforms.",
        ValidationStatus::Warning, ValidationSeverity::Warning));
    return report;
#else
#ifndef SHT_HAS_ASIO
    report.add(makeAsioIssue(
        "asio.backend-not-compiled",
        "ASIO backend is not compiled in this build.",
        "SHT_HAS_ASIO is not defined, so ASIO COM probing is unavailable.",
        "Build with third_party/asio-sdk/asio_iface.h present.",
        ValidationStatus::Failed, ValidationSeverity::Error));
    return report;
#else
    ASIOContext ctx;
    ctx.enumerate();

    const std::string effectiveDriver = driverName.empty() ? "FlexASIO" : driverName;
    const ASIODriverEntry* entry = ctx.findByName(effectiveDriver);
    if (!entry) {
        report.add(makeAsioIssue(
            "asio.instantiation.driver-not-found",
            "ASIO driver not found for instantiation probe: '" + effectiveDriver + "'.",
            "Available drivers: " + ctx.driverListSummary() + ".",
            "Install/select a valid ASIO driver.",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    CLSID clsid{};
    std::wstring wclsid(entry->clsid.begin(), entry->clsid.end());
    if (FAILED(CLSIDFromString(wclsid.c_str(), &clsid))) {
        report.add(makeAsioIssue(
            "asio.instantiation.invalid-clsid",
            "Configured ASIO driver has an invalid CLSID.",
            "Driver '" + effectiveDriver + "' CLSID='" + entry->clsid + "'.",
            "Reinstall the driver so the registry CLSID is valid.",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    IUnknown* unk = nullptr;
    const HRESULT hrCreate = CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER,
                                              IID_IUnknown, reinterpret_cast<void**>(&unk));
    if (FAILED(hrCreate) || !unk) {
        report.add(makeAsioIssue(
            "asio.instantiation.cocreate-failed",
            "ASIO COM instantiation failed for '" + effectiveDriver + "'.",
            "CoCreateInstance(IUnknown) failed with HRESULT " + hrHex(hrCreate) + ".",
            "Reinstall/update the ASIO driver and verify architecture compatibility (x64).",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    long qHr = E_NOINTERFACE;
    std::string iidUsed;
    const bool ok = queryIASIO(unk, clsid, qHr, iidUsed);
    unk->Release();

    if (!ok) {
        report.add(makeAsioIssue(
            "asio.instantiation.no-interface",
            "ASIO driver instantiated but IASIO interface probe failed.",
            "QueryInterface failed (last HRESULT " + hrHex(qHr) +
                ") after trying IID_IASIO variants and CLSID-as-IID.",
            "Use another driver version or update SHT ASIO interface probing.",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    report.add(makeAsioIssue(
        "asio.instantiation.ok",
        "ASIO driver COM probe succeeded: '" + effectiveDriver + "'.",
        "Driver instantiated and IASIO-compatible interface acquired via " + iidUsed + ".",
        "",
        ValidationStatus::Passed, ValidationSeverity::Info));
    return report;
#endif
#endif
}

} // namespace sht
