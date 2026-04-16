#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// SafeModeScreen
//
// Shown when AppState == SafeMode.
// Displays the reason, config path, and Retry / Exit actions.
// ─────────────────────────────────────────────────────────────────────────────

#include <string>

namespace sht::screens {

enum class SafeModeAction { None, Retry, Exit };

SafeModeAction RenderSafeMode(const std::string& reason,
                              const std::string& configPath);

} // namespace sht::screens
