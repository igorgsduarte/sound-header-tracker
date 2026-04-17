#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// AdvancedSettingsScreen
//
// Tabbed settings panel.
// Tabs: Audio Routing | Tracking | HRTF | Profiles | Games
// ─────────────────────────────────────────────────────────────────────────────

#include "ui/SettingsPresenter.h"
#include "ui/TrackingConfigPresenter.h"
#include "audio/DeviceManager.h"
#include <vector>

namespace sht::screens {

enum class SettingsAction {
    None,
    Save,
    Discard,
    TestConnection,
    BrowseHrtf,
    Close,
};

SettingsAction RenderAdvancedSettings(SettingsViewModel&                vm,
                                      TrackingConfigViewModel&           trackVm,
                                      const std::vector<AudioDeviceInfo>& inputDevices,
                                      const std::vector<AudioDeviceInfo>& outputDevices);

} // namespace sht::screens
