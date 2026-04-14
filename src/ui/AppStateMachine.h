#pragma once

#include <functional>
#include <string>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// Application states — ordered by the startup sequence.
// ─────────────────────────────────────────────────────────────────────────────
enum class AppState {
    Splash,       // Initial screen while the app loads.
    Validating,   // Running dependency / device checks.
    GuidedSetup,  // Blocking issues found; user must complete setup wizard.
    Dashboard,    // All checks passed; main experience is active.
    SafeMode,     // Unrecoverable problem; limited read-only mode.
};

// Events that drive state transitions.
enum class AppEvent {
    ValidationStarted,   // Splash triggers background validation.
    ValidationPassed,    // All checks OK (or only warnings).
    ValidationFailed,    // At least one blocking issue.
    SetupCompleted,      // User finished the guided setup wizard.
    SetupCancelled,      // User dismissed/cancelled the wizard.
    ForceSafeMode,       // Runtime error — fall back unconditionally.
    Reset,               // Return to Splash (e.g. change profile).
};

[[nodiscard]] inline const char* toString(AppState s) noexcept {
    switch (s) {
        case AppState::Splash:      return "splash";
        case AppState::Validating:  return "validating";
        case AppState::GuidedSetup: return "guided-setup";
        case AppState::Dashboard:   return "dashboard";
        case AppState::SafeMode:    return "safe-mode";
    }
    return "unknown";
}

[[nodiscard]] inline const char* toString(AppEvent e) noexcept {
    switch (e) {
        case AppEvent::ValidationStarted: return "validation-started";
        case AppEvent::ValidationPassed:  return "validation-passed";
        case AppEvent::ValidationFailed:  return "validation-failed";
        case AppEvent::SetupCompleted:    return "setup-completed";
        case AppEvent::SetupCancelled:    return "setup-cancelled";
        case AppEvent::ForceSafeMode:     return "force-safe-mode";
        case AppEvent::Reset:             return "reset";
    }
    return "unknown";
}

// ─────────────────────────────────────────────────────────────────────────────
// AppStateMachine
//
// Single-threaded, callback-driven.  UI components send events; the machine
// transitions and notifies the registered observer.  No GUI toolkit dependency.
// ─────────────────────────────────────────────────────────────────────────────
class AppStateMachine {
public:
    using StateObserver = std::function<void(AppState from, AppState to, AppEvent event)>;

    AppStateMachine() = default;

    // Register a callback that fires whenever the state changes.
    void onStateChange(StateObserver observer) { observer_ = std::move(observer); }

    // Current state.
    [[nodiscard]] AppState currentState() const noexcept { return state_; }

    // Returns true if the event caused a transition.
    // Returns false and leaves the state unchanged if the event is not valid
    // for the current state (guard failed).
    bool send(AppEvent event);

    // Convenience query helpers.
    [[nodiscard]] bool isIdle()     const noexcept { return state_ == AppState::Dashboard; }
    [[nodiscard]] bool isSafeMode() const noexcept { return state_ == AppState::SafeMode;  }

private:
    AppState state_ = AppState::Splash;
    StateObserver observer_;

    // Apply transition and fire observer.
    void transition(AppState next, AppEvent event);
};

} // namespace sht
