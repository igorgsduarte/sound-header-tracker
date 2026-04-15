#include "ui/DevicePickerPresenter.h"

#include "app/ModeCapabilities.h"

#include <algorithm>
#include <sstream>

namespace sht {

DevicePickerPresenter::DevicePickerPresenter(const DeviceManager& deviceManager,
                                             OperatingMode        mode,
                                             int                  currentInputIndex,
                                             int                  currentOutputIndex,
                                             double               currentSampleRate)
    : deviceMgr_(deviceManager)
    , sampleRate_(currentSampleRate > 0.0 ? currentSampleRate : 48000.0)
{
    vm_.mode                = mode;
    vm_.selectedInputIndex  = currentInputIndex;
    vm_.selectedOutputIndex = currentOutputIndex;
    refresh();
}

void DevicePickerPresenter::refresh() {
    vm_.inputDevices.clear();
    vm_.outputDevices.clear();
    vm_.previewRan = false;

    const auto& devs = deviceMgr_.devices();
    for (const auto& d : devs) {
        if (d.maxInputChannels > 0) {
            vm_.inputDevices.push_back({d, true, {}});
        }
        if (d.maxOutputChannels > 0) {
            vm_.outputDevices.push_back({d, true, {}});
        }
    }

    annotateDevices(vm_.mode);
    validateSelection();
    notify();
}

void DevicePickerPresenter::annotateDevices(OperatingMode mode) {
    const ModeRequirements req = requirementsFor(mode);

    for (auto& entry : vm_.inputDevices) {
        if (entry.info.maxInputChannels < req.minInputChannels) {
            entry.compatible = false;
            entry.incompatibilityReason =
                "Only " + std::to_string(entry.info.maxInputChannels) +
                " input channel(s); " + std::to_string(req.minInputChannels) +
                " required for " + std::string(toString(mode)) + " mode.";
        }
    }

    for (auto& entry : vm_.outputDevices) {
        if (entry.info.maxOutputChannels < req.minOutputChannels) {
            entry.compatible = false;
            entry.incompatibilityReason =
                "Only " + std::to_string(entry.info.maxOutputChannels) +
                " output channel(s); " + std::to_string(req.minOutputChannels) +
                " required.";
        }
    }
}

void DevicePickerPresenter::selectInput(int deviceIndex) {
    vm_.selectedInputIndex = deviceIndex;
    vm_.previewRan = false;
    validateSelection();
    notify();
}

void DevicePickerPresenter::selectOutput(int deviceIndex) {
    vm_.selectedOutputIndex = deviceIndex;
    vm_.previewRan = false;
    validateSelection();
    notify();
}

void DevicePickerPresenter::validateSelection() {
    vm_.pairValidation = ValidationReport{};
    vm_.pairIsValid    = false;

    const ModeRequirements req = requirementsFor(vm_.mode);

    AudioStreamRequest request;
    request.inputDevice    = vm_.selectedInputIndex;
    request.outputDevice   = vm_.selectedOutputIndex;
    request.inputChannels  = req.requiredInputChannels > 0
                                 ? req.requiredInputChannels
                                 : req.minInputChannels;
    request.outputChannels = req.requiredOutputChannels;
    request.sampleRate     = sampleRate_;

    const DeviceValidationReport dvr = deviceMgr_.validateSelection(request);

    for (const auto& issue : dvr.issues) {
        ValidationIssue vi;
        vi.code        = issue.code;
        vi.component   = "audio";
        vi.status      = issue.blocking ? ValidationStatus::Failed : ValidationStatus::Warning;
        vi.severity    = issue.blocking ? ValidationSeverity::Error : ValidationSeverity::Warning;
        vi.summary     = issue.summary;
        vi.detail      = issue.detail;
        vi.remediation = issue.remediation;
        vm_.pairValidation.add(vi);
    }

    vm_.pairIsValid = !vm_.pairValidation.hasBlockingIssues();
}

void DevicePickerPresenter::testCurrentSelection() {
    vm_.previewRan    = true;
    vm_.previewPassed = false;
    vm_.previewMessage = "";

    if (!vm_.pairIsValid) {
        vm_.previewMessage = "Cannot test: device pair has blocking issues. "
                             "Fix them before running a preview.";
        notify();
        return;
    }

    // Dry-run: simply re-validate and report.  A real implementation would
    // attempt to open a zero-length stream and close it immediately.
    const ModeRequirements req = requirementsFor(vm_.mode);
    AudioStreamRequest request;
    request.inputDevice    = vm_.selectedInputIndex;
    request.outputDevice   = vm_.selectedOutputIndex;
    request.inputChannels  = req.requiredInputChannels > 0
                                 ? req.requiredInputChannels
                                 : req.minInputChannels;
    request.outputChannels = req.requiredOutputChannels;
    request.sampleRate     = sampleRate_;

    const DeviceValidationReport dvr = deviceMgr_.validateSelection(request);
    vm_.previewPassed  = dvr.ok();
    vm_.previewMessage = dvr.ok()
        ? "Device pair validated successfully — ready to use."
        : "Validation failed: " + (dvr.issues.empty() ? "unknown error" : dvr.issues.front().summary);

    notify();
}

bool DevicePickerPresenter::applySelection() {
    if (!vm_.pairIsValid) return false;
    if (onApply_) {
        onApply_(vm_.selectedInputIndex, vm_.selectedOutputIndex);
    }
    return true;
}

} // namespace sht
