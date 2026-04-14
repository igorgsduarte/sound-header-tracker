#pragma once

#include "app/MusicModePolicy.h"
#include "app/MusicModeValidator.h"
#include "app/PresetCatalog.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"
#include "pipeline/MusicModePipeline.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// View model for Music mode output-first routing (F4-M2).
//
// The UX deliberately surfaces output selection first because the user's
// primary action is "I want to listen through my headphones" rather than
// "I want to route audio from a source".  Input is secondary.
// ─────────────────────────────────────────────────────────────────────────────
struct MusicRoutingViewModel {
    // Output (headphones) — shown first in the UI.
    std::vector<AudioDeviceInfo> outputDevices;
    int                          selectedOutputIndex = -1;
    bool                         outputValid         = false;

    // Input (stereo source) — shown second; optional note about channel count.
    std::vector<AudioDeviceInfo> inputDevices;
    int                          selectedInputIndex  = -1;
    bool                         inputValid          = false;
    std::string                  inputChannelNote;   // e.g. "Stereo (2 ch)"

    ValidationReport             validationResult;
};

// ─────────────────────────────────────────────────────────────────────────────
// View model for Music mode presets + bypass (F4-M3 / F4-M4).
// ─────────────────────────────────────────────────────────────────────────────
struct MusicControlsViewModel {
    std::vector<Preset> presets;
    std::string         activePresetId;

    bool   bypassActive    = false;   // true = A/B pass-through
    bool   trackingEnabled = false;   // user opt-in
    bool   headLocked      = true;    // derived from tracking state

    // Bypass comparison state
    std::string bypassLabel;          // "Bypass ON (dry)" or "Bypass OFF (binaural)"
};

// ─────────────────────────────────────────────────────────────────────────────
// MusicModePresenter (F4-M2 + F4-M4)
//
// Drives both the routing panel and the controls panel for Music mode.
// Uses output-first UX: the user picks headphones first, stereo source second.
// Exposes bypass toggle for real-time A/B comparison without stopping the stream.
// ─────────────────────────────────────────────────────────────────────────────
class MusicModePresenter {
public:
    using RoutingChanged  = std::function<void(const MusicRoutingViewModel&)>;
    using ControlsChanged = std::function<void(const MusicControlsViewModel&)>;

    MusicModePresenter(const AppConfig&    config,
                       const DeviceManager& deviceManager,
                       MusicModePipeline*  pipeline);   // may be nullptr if not yet running

    void onRoutingChanged(RoutingChanged cb)   { onRoutingCb_  = std::move(cb); }
    void onControlsChanged(ControlsChanged cb) { onControlsCb_ = std::move(cb); }

    // Populate both view models from the current device state and active preset.
    void refresh();

    [[nodiscard]] const MusicRoutingViewModel&  routing()  const noexcept { return routing_;  }
    [[nodiscard]] const MusicControlsViewModel& controls() const noexcept { return controls_; }

    // ── Routing actions ───────────────────────────────────────────────────────

    // Output-first: select headphones before input.
    void selectOutputDevice(int deviceIndex);
    void selectInputDevice(int deviceIndex);
    [[nodiscard]] ValidationReport validateRouting() const;

    // ── Preset actions ────────────────────────────────────────────────────────

    void applyPreset(const std::string& presetId);

    // ── A/B bypass toggle (F4-M4) ─────────────────────────────────────────────

    // Toggle bypass; when active the pipeline passes audio through unprocessed.
    void setBypass(bool bypass);
    void toggleBypass();

    // Enable/disable optional head tracking.
    void setTrackingEnabled(bool enabled);

private:
    const AppConfig&     config_;
    const DeviceManager& deviceMgr_;
    MusicModePipeline*   pipeline_;
    MusicModeValidator   validator_;

    MusicRoutingViewModel  routing_;
    MusicControlsViewModel controls_;
    MusicModePolicy        policy_;

    RoutingChanged  onRoutingCb_;
    ControlsChanged onControlsCb_;

    void buildRoutingDeviceLists();
    void validateAndAnnotateRouting();
    void refreshControls();
    void notifyRouting()  { if (onRoutingCb_)  onRoutingCb_(routing_);  }
    void notifyControls() { if (onControlsCb_) onControlsCb_(controls_); }
};

} // namespace sht
