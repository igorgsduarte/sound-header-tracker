#include "app/DependencyValidator.h"

#include "app/ModeCapabilities.h"
#include "audio/Ambisonics.h"

#include <bit>
#include <filesystem>
#include <utility>

namespace sht {

namespace {

constexpr int kExpectedOutputChannels = 2;

ValidationIssue makeIssue(std::string code,
                           std::string summary,
                           std::string detail,
                           std::string remediation,
                           ValidationStatus status,
                           ValidationSeverity severity,
                           std::string component = "bootstrap") {
    ValidationIssue issue;
    issue.code = std::move(code);
    issue.component = std::move(component);
    issue.status = status;
    issue.severity = severity;
    issue.summary = std::move(summary);
    issue.detail = std::move(detail);
    issue.remediation = std::move(remediation);
    return issue;
}

} // namespace

ValidationReport DependencyValidator::validateStartup(const AppConfig& config,
                                                      const DeviceManager& deviceManager,
                                                      OperatingMode mode) const {
    ValidationReport report;
    const ModeRequirements req = requirementsFor(mode);

    if (config.engine.sampleRate <= 0.0) {
        report.add(makeIssue(
            "engine.sample-rate",
            "Sample rate must be positive.",
            "engine.audio.sample_rate=" + std::to_string(config.engine.sampleRate),
            "Set engine.audio.sample_rate to a positive device-supported value such as 48000.",
            ValidationStatus::Failed,
            ValidationSeverity::Error));
    }

    if (config.engine.bufferSize <= 0) {
        report.add(makeIssue(
            "engine.buffer-size-positive",
            "Buffer size must be greater than zero.",
            "engine.audio.buffer_size=" + std::to_string(config.engine.bufferSize),
            "Set engine.audio.buffer_size to a positive value within the supported RT block range.",
            ValidationStatus::Failed,
            ValidationSeverity::Error));
    } else if (config.engine.bufferSize > static_cast<int>(kMaxBlockSize)) {
        report.add(makeIssue(
            "engine.buffer-size-range",
            "Buffer size exceeds the current pre-allocated RT limit.",
            "engine.audio.buffer_size=" + std::to_string(config.engine.bufferSize) +
                ", supported maximum is " + std::to_string(kMaxBlockSize) + ".",
            "Lower engine.audio.buffer_size so it stays within the fixed callback scratch buffers.",
            ValidationStatus::Failed,
            ValidationSeverity::Error));
    } else if (!std::has_single_bit(static_cast<unsigned int>(config.engine.bufferSize))) {
        report.add(makeIssue(
            "engine.buffer-size-shape",
            "Buffer size is valid but not a power of two.",
            "engine.audio.buffer_size=" + std::to_string(config.engine.bufferSize),
            "Prefer 32, 64, 128 or 256 samples for easier latency tuning and DSP reasoning.",
            ValidationStatus::Warning,
            ValidationSeverity::Warning));
    }

    // Input channel validation is mode-specific.
    if (req.requiredInputChannels > 0 &&
        config.engine.inputChannels != req.requiredInputChannels) {
        report.add(makeIssue(
            "engine.input-channels",
            std::string("Mode '") + toString(mode) + "' requires " +
                std::to_string(req.requiredInputChannels) + " input channels.",
            "engine.audio.input_channels=" + std::to_string(config.engine.inputChannels) +
                ", expected " + std::to_string(req.requiredInputChannels) + ".",
            req.requiredInputChannels == 8
                ? "Keep engine.audio.input_channels at 8 for Games mode (7.1 surround)."
                : "Set engine.audio.input_channels to match the mode requirement.",
            ValidationStatus::Failed,
            ValidationSeverity::Error));
    } else if (req.requiredInputChannels < 0) {
        if (config.engine.inputChannels < req.minInputChannels ||
            config.engine.inputChannels > req.maxInputChannels) {
            report.add(makeIssue(
                "engine.input-channels-range",
                std::string("Input channels out of range for mode '") + toString(mode) + "'.",
                "engine.audio.input_channels=" + std::to_string(config.engine.inputChannels) +
                    ", valid range is " + std::to_string(req.minInputChannels) +
                    ".." + std::to_string(req.maxInputChannels) + ".",
                "Set engine.audio.input_channels within the allowed range for this mode.",
                ValidationStatus::Failed,
                ValidationSeverity::Error));
        }
    }

    if (config.engine.outputChannels != kExpectedOutputChannels) {
        report.add(makeIssue(
            "engine.output-channels",
            "The current binaural renderer requires stereo output.",
            "engine.audio.output_channels=" + std::to_string(config.engine.outputChannels) +
                ", expected " + std::to_string(kExpectedOutputChannels) + ".",
            "Set engine.audio.output_channels to 2 so the stream matches the binaural renderer contract.",
            ValidationStatus::Failed,
            ValidationSeverity::Error));
    }

    // Tracker validation is only required for Games mode.
    if (req.trackingRequired) {
        if (config.engine.trackerHost.empty()) {
            report.add(makeIssue(
                "tracking.host-empty",
                "Tracker host cannot be empty.",
                "engine.tracking.host is empty.",
                "Set engine.tracking.host to 127.0.0.1, localhost or another valid IPv4 bind host.",
                ValidationStatus::Failed,
                ValidationSeverity::Error));
        }

        if (config.engine.trackerPort <= 0 || config.engine.trackerPort > 65535) {
            report.add(makeIssue(
                "tracking.port-range",
                "Tracker port must stay within the UDP port range.",
                "engine.tracking.port=" + std::to_string(config.engine.trackerPort),
                "Set engine.tracking.port to a value between 1 and 65535.",
                ValidationStatus::Failed,
                ValidationSeverity::Error));
        }

        if (config.engine.predictionHorizonMs < 0.0) {
            report.add(makeIssue(
                "tracking.prediction-horizon",
                "Prediction horizon cannot be negative.",
                "engine.tracking.prediction_horizon_ms=" +
                    std::to_string(config.engine.predictionHorizonMs),
                "Set engine.tracking.prediction_horizon_ms to zero or a small positive value.",
                ValidationStatus::Failed,
                ValidationSeverity::Error));
        } else if (config.engine.predictionHorizonMs > 20.0) {
            report.add(makeIssue(
                "tracking.prediction-horizon-warning",
                "Prediction horizon is unusually large for a low-latency head tracker.",
                "engine.tracking.prediction_horizon_ms=" +
                    std::to_string(config.engine.predictionHorizonMs),
                "Keep the horizon around 5-10 ms unless you are compensating for a measured pipeline delay.",
                ValidationStatus::Warning,
                ValidationSeverity::Warning));
        }
    } else if (req.trackingSupported && config.engine.predictionHorizonMs < 0.0) {
        report.add(makeIssue(
            "tracking.prediction-horizon",
            "Prediction horizon cannot be negative.",
            "engine.tracking.prediction_horizon_ms=" +
                std::to_string(config.engine.predictionHorizonMs),
            "Set engine.tracking.prediction_horizon_ms to zero or a small positive value.",
            ValidationStatus::Failed,
            ValidationSeverity::Error));
    }

    if (config.engine.hrtfPath.empty()) {
        report.add(makeIssue(
            "hrtf.synthetic-fallback",
            "No HRTF asset path is configured; the synthetic dataset will be used.",
            "engine.hrtf.path is empty.",
            "Point engine.hrtf.path to a CIPIC directory or SOFA file when you want non-synthetic rendering.",
            ValidationStatus::Warning,
            ValidationSeverity::Warning,
            "hrtf"));
    } else {
        std::error_code ec;
        if (!std::filesystem::exists(config.engine.hrtfPath, ec)) {
            report.add(makeIssue(
                "hrtf.path-missing",
                "Configured HRTF path does not exist; runtime will fall back to synthetic data.",
                "engine.hrtf.path='" + config.engine.hrtfPath + "'",
                "Fix the path or clear engine.hrtf.path to make the fallback explicit.",
                ValidationStatus::Warning,
                ValidationSeverity::Warning,
                "hrtf"));
        }
    }

    if (deviceManager.devices().empty()) {
        report.add(makeIssue(
            "audio.no-devices",
            "No PortAudio devices were enumerated.",
            "DeviceManager returned an empty device list.",
            "Install or enable at least one input and one output device before starting the engine.",
            ValidationStatus::Failed,
            ValidationSeverity::Error,
            "audio"));
        return report;
    }

    if (config.engine.sampleRate > 0.0 &&
        config.engine.inputChannels > 0 &&
        config.engine.outputChannels > 0) {
        AudioStreamRequest request;
        request.inputDevice    = config.engine.inputDevice;
        request.outputDevice   = config.engine.outputDevice;
        request.inputChannels  = config.engine.inputChannels;
        request.outputChannels = config.engine.outputChannels;
        request.sampleRate     = config.engine.sampleRate;

        const DeviceValidationReport deviceReport = deviceManager.validateSelection(request);
        for (const auto& issue : deviceReport.issues) {
            report.add(makeIssue(
                issue.code,
                issue.summary,
                issue.detail,
                issue.remediation,
                issue.blocking ? ValidationStatus::Failed : ValidationStatus::Warning,
                issue.blocking ? ValidationSeverity::Error : ValidationSeverity::Warning,
                "devices"));
        }
    }

    if (config.app.preferredGuiStack != "qt6-widgets") {
        report.add(makeIssue(
            "app.gui-stack",
            "This config overrides the Windows-first GUI stack decision recorded for phase 1.",
            "app.windows.preferred_gui_stack='" + config.app.preferredGuiStack + "'",
            "Keep the value at 'qt6-widgets' until the desktop shell is implemented and intentionally revisited.",
            ValidationStatus::Warning,
            ValidationSeverity::Warning,
            "app"));
    }

    return report;
}

} // namespace sht
