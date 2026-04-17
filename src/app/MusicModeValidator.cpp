#include "app/MusicModeValidator.h"

#include "app/MusicModePolicy.h"

#include <filesystem>
#include <string>

namespace sht {

namespace {

ValidationIssue makeMusicIssue(std::string code,
                                std::string summary,
                                std::string detail,
                                std::string remediation,
                                ValidationStatus status,
                                ValidationSeverity severity,
                                std::string component = "audio") {
    ValidationIssue i;
    i.code        = std::move(code);
    i.component   = std::move(component);
    i.status      = status;
    i.severity    = severity;
    i.summary     = std::move(summary);
    i.detail      = std::move(detail);
    i.remediation = std::move(remediation);
    return i;
}

} // namespace

ValidationReport MusicModeValidator::validate(const AppConfig&     config,
                                               const DeviceManager& deviceManager) const {
    ValidationReport report;

    // ── Output device ─────────────────────────────────────────────────────────
    // Music mode only requires a working stereo output (headphones).
    if (deviceManager.devices().empty()) {
        report.add(makeMusicIssue(
            "music.no-devices",
            "No audio devices found.",
            "No active WASAPI audio endpoints were found.",
            "Connect an output device (headphones or speakers) and restart.",
            ValidationStatus::Failed, ValidationSeverity::Error));
        return report;
    }

    const int outIdx = deviceManager.outputIndex();
    bool outputOk = false;
    if (outIdx >= 0) {
        for (const auto& d : deviceManager.devices()) {
            if (d.index == outIdx && d.maxOutputChannels >= MusicModePolicy::kOutputChannels) {
                outputOk = true;
                break;
            }
        }
    } else {
        // Default output device — check that at least one output device exists.
        for (const auto& d : deviceManager.devices()) {
            if (d.maxOutputChannels >= MusicModePolicy::kOutputChannels) {
                outputOk = true;
                break;
            }
        }
    }

    if (!outputOk) {
        report.add(makeMusicIssue(
            "music.output-device",
            "No stereo output device is available.",
            "Music mode requires at least one output device with 2 channels.",
            "Connect headphones or speakers, then select them as the output device.",
            ValidationStatus::Failed, ValidationSeverity::Error));
    }

    // ── Input channels ───────────────────────────────────────────────────────
    // Music accepts 1–8; just warn if the configured count is outside range.
    if (config.engine.inputChannels < MusicModePolicy::kMinInputChannels ||
        config.engine.inputChannels > MusicModePolicy::kMaxInputChannels) {
        report.add(makeMusicIssue(
            "music.input-channels",
            "Input channel count is outside the supported range for Music mode.",
            "engine.audio.input_channels=" + std::to_string(config.engine.inputChannels) +
                ", supported range is " +
                std::to_string(MusicModePolicy::kMinInputChannels) + "–" +
                std::to_string(MusicModePolicy::kMaxInputChannels) + ".",
            "Set engine.audio.input_channels to 1 or 2 for typical stereo input.",
            ValidationStatus::Failed, ValidationSeverity::Error));
    }

    // ── HRTF ─────────────────────────────────────────────────────────────────
    // Missing HRTF is acceptable (synthetic fallback) — warn only.
    if (config.engine.hrtfPath.empty()) {
        report.add(makeMusicIssue(
            "music.hrtf-synthetic",
            "No HRTF configured — using built-in synthetic dataset.",
            "engine.hrtf.path is empty.",
            "For best results, point engine.hrtf.path to a personalised SOFA file.",
            ValidationStatus::Warning, ValidationSeverity::Warning,
            "hrtf"));
    } else {
        std::error_code ec;
        if (!std::filesystem::exists(config.engine.hrtfPath, ec)) {
            report.add(makeMusicIssue(
                "music.hrtf-missing",
                "Configured HRTF path does not exist — will fall back to synthetic.",
                "engine.hrtf.path='" + config.engine.hrtfPath + "'",
                "Fix the path or clear it to make the synthetic fallback explicit.",
                ValidationStatus::Warning, ValidationSeverity::Warning,
                "hrtf"));
        }
    }

    // ── Explicit Music-mode no-ops (documented for the GUI) ──────────────────
    // These are informational: the GUI can use them to hide irrelevant controls.
    report.add(makeMusicIssue(
        "music.tracker-not-required",
        "Head tracker is optional in Music mode.",
        "Tracking is disabled by default; enable it in settings for world-locked audio.",
        "",
        ValidationStatus::Passed, ValidationSeverity::Info,
        "tracker"));

    report.add(makeMusicIssue(
        "music.virtual-device-not-required",
        "No virtual audio device is needed for Music mode.",
        "Music mode accepts any stereo input — system loopback or a physical device.",
        "",
        ValidationStatus::Passed, ValidationSeverity::Info,
        "audio"));

    return report;
}

} // namespace sht
