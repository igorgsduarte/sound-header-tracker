#pragma once

#include "app/OperatingMode.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// A single device entry in the picker list, enriched for display.
// ─────────────────────────────────────────────────────────────────────────────
struct DevicePickerEntry {
    AudioDeviceInfo info;
    bool            compatible = true;   // Meets channel/rate requirements.
    std::string     incompatibilityReason;
};

// ─────────────────────────────────────────────────────────────────────────────
// Immutable snapshot consumed by the device picker view.
// ─────────────────────────────────────────────────────────────────────────────
struct DevicePickerViewModel {
    OperatingMode mode = OperatingMode::Games;

    std::vector<DevicePickerEntry> inputDevices;
    std::vector<DevicePickerEntry> outputDevices;

    int selectedInputIndex  = -1;
    int selectedOutputIndex = -1;

    // Live pair-validation result (updated whenever selection changes).
    ValidationReport pairValidation;
    bool             pairIsValid = false;

    // Preview / test result filled after testCurrentSelection().
    bool        previewRan    = false;
    bool        previewPassed = false;
    std::string previewMessage;
};

// ─────────────────────────────────────────────────────────────────────────────
// DevicePickerPresenter
//
// Enumerates available audio devices, annotates them for compatibility with
// the active mode, allows the user to select an input/output pair and
// validates them before changes are applied to the pipeline.
// ─────────────────────────────────────────────────────────────────────────────
class DevicePickerPresenter {
public:
    using ViewModelChanged = std::function<void(const DevicePickerViewModel&)>;
    using SelectionApplied = std::function<void(int inputIndex, int outputIndex)>;

    DevicePickerPresenter(const DeviceManager& deviceManager,
                          OperatingMode        mode,
                          int                  currentInputIndex,
                          int                  currentOutputIndex,
                          double               currentSampleRate = 48000.0);

    void onViewModelChanged(ViewModelChanged cb) { onChange_ = std::move(cb); }
    void onSelectionApplied(SelectionApplied cb) { onApply_  = std::move(cb); }

    // Rebuild device lists from the DeviceManager.
    void refresh();

    [[nodiscard]] const DevicePickerViewModel& viewModel() const noexcept { return vm_; }

    // ── User actions ─────────────────────────────────────────────────────────

    void selectInput(int deviceIndex);
    void selectOutput(int deviceIndex);

    // Run a lightweight compatibility check for the selected pair.
    // Populates vm_.pairValidation and vm_.pairIsValid.
    void validateSelection();

    // Simulate opening the stream (dry-run preview).
    // Sets vm_.previewRan, vm_.previewPassed and vm_.previewMessage.
    void testCurrentSelection();

    // Commit the current selection.
    // Calls onSelectionApplied if set and the pair is valid.
    bool applySelection();

private:
    const DeviceManager& deviceMgr_;
    double sampleRate_ = 48000.0;
    DevicePickerViewModel vm_;
    ViewModelChanged onChange_;
    SelectionApplied onApply_;

    // Annotate each device entry for the current mode requirements.
    void annotateDevices(OperatingMode mode);

    void notify() { if (onChange_) onChange_(vm_); }
};

} // namespace sht
