#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// ImGuiAppShell
//
// Win32 + OpenGL3 + Dear ImGui application host.
// Replaces Win32AppShell as the graphical entry point for the SHT application.
//
// Creates an 800×600 fixed-size window, initialises an OpenGL context,
// applies the SHT design theme, and runs the main message + render loop.
// Screen dispatch is driven by AppStateMachine::currentState().
// ─────────────────────────────────────────────────────────────────────────────

#include "app/Config.h"
#include "app/Validation.h"

#include <string>

namespace sht {

int runImGuiAppShell(AppConfig        config,
                     std::string      configPath,
                     ValidationReport startupReport);

} // namespace sht
