#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// DiagnosticsScreen
//
// Real-time diagnostics panel.
// Sections:
//   • Latency graph (ImPlot, rolling 5-second window)
//   • Live orientation readout (yaw / pitch / roll)
//   • Connection test tool
//   • Debug log area (scrolling, last 200 lines)
// ─────────────────────────────────────────────────────────────────────────────

#include "ui/SettingsPresenter.h"
#include "util/Orientation.h"

#include <deque>
#include <string>

namespace sht {

// External state fed into DiagnosticsScreen from the main shell.
struct DiagnosticsData {
    double          lastCallbackMs    = 0.0;     // Latest audio callback duration
    Orientation     headOrientation;              // Live tracker orientation
    bool            trackerConnected  = false;
    bool            audioRunning      = false;
    std::string     connectionTestResult;         // Empty until tested

    // Latency ring buffer (shared reference — push from audio thread, read on UI thread).
    // UI owns the deque; shell pushes samples at ~30 Hz.
    std::deque<float>* latencySamples = nullptr;  // ≤150 samples
};

} // namespace sht

namespace sht::screens {

enum class DiagnosticsAction {
    None,
    TestConnection,
    RestartEngine,
    ForceSafeMode,
    ClearLog,
    Close,
};

DiagnosticsAction RenderDiagnostics(const DiagnosticsData&       data,
                                    const DiagnosticsSettings&   settings,
                                    std::deque<std::string>&     logLines);

} // namespace sht::screens
