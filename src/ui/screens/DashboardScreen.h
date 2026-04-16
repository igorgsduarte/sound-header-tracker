#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// DashboardScreen
//
// Main operational view when AppState == Dashboard.
// Left column: audio device config + start/stop.
// Right column: spatial radar + tracker health + preset row.
// Bottom: status bar (mode, pipeline LED, latency).
// ─────────────────────────────────────────────────────────────────────────────

#include "ui/DashboardPresenter.h"
#include "audio/DeviceManager.h"
#include <string>
#include <vector>

namespace sht {

// Dashboard action events raised back to the shell.
enum class DashboardAction {
    None,
    StartAudio,
    StopAudio,
    OpenSettings,
    OpenDiagnostics,
    RunValidation,
    SwitchModeGames,
    SwitchModeMusic,
    SwitchPreset,
    OpenGuidedSetup,
};

struct DashboardEvent {
    DashboardAction action  = DashboardAction::None;
    std::string     payload; // presetId for SwitchPreset
};

} // namespace sht

namespace sht::screens {

// Render one frame of the dashboard.
// Returns the action the user triggered (None if nothing happened).
DashboardEvent RenderDashboard(const DashboardViewModel&        vm,
                               const std::vector<AudioDeviceInfo>& inputDevices,
                               const std::vector<AudioDeviceInfo>& outputDevices,
                               int& selectedInputIdx,
                               int& selectedOutputIdx);

} // namespace sht::screens
