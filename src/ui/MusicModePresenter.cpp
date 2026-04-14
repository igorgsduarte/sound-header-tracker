#include "ui/MusicModePresenter.h"

#include <algorithm>
#include <string>

namespace usa {

MusicModePresenter::MusicModePresenter(const AppConfig&    config,
                                        const DeviceManager& deviceManager,
                                        MusicModePipeline*  pipeline)
    : config_(config)
    , deviceMgr_(deviceManager)
    , pipeline_(pipeline)
    , controls_{}
    , policy_{}
{}

void MusicModePresenter::refresh() {
    buildRoutingDeviceLists();
    validateAndAnnotateRouting();
    refreshControls();
    notifyRouting();
    notifyControls();
}

// ── Routing ────────────────────────────────────────────────────────────────

void MusicModePresenter::buildRoutingDeviceLists() {
    routing_.outputDevices.clear();
    routing_.inputDevices.clear();

    for (const auto& d : deviceMgr_.devices()) {
        if (d.maxOutputChannels >= MusicModePolicy::kOutputChannels)
            routing_.outputDevices.push_back(d);
        if (d.maxInputChannels >= MusicModePolicy::kMinInputChannels)
            routing_.inputDevices.push_back(d);
    }

    // Preserve or default the selected output index.
    const int cfgOut = config_.engine.outputDeviceIndex;
    routing_.selectedOutputIndex = cfgOut;

    // Preserve or default the selected input index.
    const int cfgIn = config_.engine.inputDeviceIndex;
    routing_.selectedInputIndex = cfgIn;
}

void MusicModePresenter::validateAndAnnotateRouting() {
    routing_.outputValid = false;
    routing_.inputValid  = false;
    routing_.inputChannelNote.clear();

    for (const auto& d : routing_.outputDevices) {
        if (d.index == routing_.selectedOutputIndex) {
            routing_.outputValid = true;
            break;
        }
    }

    for (const auto& d : routing_.inputDevices) {
        if (d.index == routing_.selectedInputIndex) {
            routing_.inputValid = true;
            const int ch = d.maxInputChannels;
            if (ch >= 8)
                routing_.inputChannelNote = "7.1 Surround (" + std::to_string(ch) + " ch)";
            else if (ch >= 6)
                routing_.inputChannelNote = "5.1 Surround (" + std::to_string(ch) + " ch)";
            else if (ch == 2)
                routing_.inputChannelNote = "Stereo (2 ch)";
            else
                routing_.inputChannelNote = "Mono (" + std::to_string(ch) + " ch)";
            break;
        }
    }

    routing_.validationResult = validator_.validate(config_, deviceMgr_);
}

void MusicModePresenter::selectOutputDevice(int deviceIndex) {
    routing_.selectedOutputIndex = deviceIndex;
    validateAndAnnotateRouting();
    notifyRouting();
}

void MusicModePresenter::selectInputDevice(int deviceIndex) {
    routing_.selectedInputIndex = deviceIndex;
    validateAndAnnotateRouting();
    notifyRouting();
}

ValidationReport MusicModePresenter::validateRouting() const {
    return validator_.validate(config_, deviceMgr_);
}

// ── Presets ────────────────────────────────────────────────────────────────

void MusicModePresenter::refreshControls() {
    // Show only Music-mode presets.
    controls_.presets.clear();
    for (const auto& p : PresetCatalog::all()) {
        if (p.mode == OperatingMode::Music)
            controls_.presets.push_back(p);
    }

    // Sync bypass from pipeline if live.
    if (pipeline_ && pipeline_->isRunning()) {
        controls_.bypassActive = pipeline_->isBypassed();
    }

    controls_.bypassLabel = controls_.bypassActive
        ? "Bypass ON (dry signal, no binaural)"
        : "Bypass OFF (binaural processing active)";

    // head-locked = not tracking
    controls_.headLocked = !controls_.trackingEnabled;
}

void MusicModePresenter::applyPreset(const std::string& presetId) {
    controls_.activePresetId = presetId;
    // In the future this will call pipeline_->applyPreset(); for now record the
    // selection in the view model so the GUI can highlight it.
    notifyControls();
}

// ── Bypass A/B (F4-M4) ────────────────────────────────────────────────────

void MusicModePresenter::setBypass(bool bypass) {
    if (pipeline_) {
        pipeline_->setBypass(bypass);
    }
    controls_.bypassActive = bypass;
    controls_.bypassLabel  = bypass
        ? "Bypass ON (dry signal, no binaural)"
        : "Bypass OFF (binaural processing active)";
    notifyControls();
}

void MusicModePresenter::toggleBypass() {
    setBypass(!controls_.bypassActive);
}

// ── Tracking ─────────────────────────────────────────────────────────────

void MusicModePresenter::setTrackingEnabled(bool enabled) {
    controls_.trackingEnabled = enabled;
    controls_.headLocked      = !enabled;
    notifyControls();
}

} // namespace usa
