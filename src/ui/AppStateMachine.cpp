#include "ui/AppStateMachine.h"

#include <cstdio>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// Transition table
//
//  Current state     │  Event                │  Next state
//  ──────────────────┼───────────────────────┼─────────────
//  Splash            │  ValidationStarted    │  Validating
//  Validating        │  ValidationPassed     │  Dashboard
//  Validating        │  ValidationFailed     │  GuidedSetup
//  GuidedSetup       │  SetupCompleted       │  Validating   (re-validate)
//  GuidedSetup       │  SetupCancelled       │  SafeMode
//  *                 │  ForceSafeMode        │  SafeMode
//  *                 │  Reset                │  Splash
// ─────────────────────────────────────────────────────────────────────────────

bool AppStateMachine::send(AppEvent event) {
    // ForceSafeMode and Reset are valid from any state.
    if (event == AppEvent::ForceSafeMode) {
        transition(AppState::SafeMode, event);
        return true;
    }
    if (event == AppEvent::Reset) {
        transition(AppState::Splash, event);
        return true;
    }

    switch (state_) {
        case AppState::Splash:
            if (event == AppEvent::ValidationStarted) {
                transition(AppState::Validating, event);
                return true;
            }
            break;

        case AppState::Validating:
            if (event == AppEvent::ValidationPassed) {
                transition(AppState::Dashboard, event);
                return true;
            }
            if (event == AppEvent::ValidationFailed) {
                transition(AppState::GuidedSetup, event);
                return true;
            }
            break;

        case AppState::GuidedSetup:
            if (event == AppEvent::SetupCompleted) {
                transition(AppState::Validating, event);
                return true;
            }
            if (event == AppEvent::SetupCancelled) {
                transition(AppState::SafeMode, event);
                return true;
            }
            break;

        case AppState::Dashboard:
            // Dashboard can re-trigger validation when the user changes settings.
            if (event == AppEvent::ValidationStarted) {
                transition(AppState::Validating, event);
                return true;
            }
            break;

        case AppState::SafeMode:
            // Safe mode is terminal unless the user resets (handled above).
            break;
    }

    return false;
}

void AppStateMachine::transition(AppState next, AppEvent event) {
    const AppState from = state_;
    state_ = next;
    if (observer_) {
        observer_(from, next, event);
    }
}

} // namespace sht
