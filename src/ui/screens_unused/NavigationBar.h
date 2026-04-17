#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// NavigationBar
//
// 48px top navigation bar rendered as an ImGui window fixed to the top of the
// screen.  Visible when AppState is Dashboard or deeper.
// ─────────────────────────────────────────────────────────────────────────────

#include "app/OperatingMode.h"
#include <string_view>

namespace sht {

enum class NavTab { Dashboard, Settings, Diagnostics };

} // namespace sht

namespace sht::screens {

struct NavBarEvent {
    bool    tabChanged    = false;
    NavTab  selectedTab   = NavTab::Dashboard;
    bool    modeChanged   = false;
    OperatingMode mode    = OperatingMode::Games;
};

// Renders the navigation bar and returns any navigation event.
// currentTab and currentMode are the live state from the shell.
NavBarEvent RenderNavigationBar(NavTab        currentTab,
                                OperatingMode currentMode,
                                std::string_view version = "1.0.0");

} // namespace sht::screens
