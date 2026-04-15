#pragma once

#include "app/Config.h"
#include "app/DependencyValidator.h"
#include "app/OperatingMode.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"
#include "ui/AppStateMachine.h"

#include <functional>
#include <atomic>
#include <future>
#include <string>
#include <vector>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// A single check-item displayed in the splash checklist.
// ─────────────────────────────────────────────────────────────────────────────
struct SplashCheckItem {
    std::string    label;       // Human-readable check name.
    std::string    component;   // "audio" | "tracker" | "hrtf" | "config" …
    ValidationStatus status     = ValidationStatus::Passed;
    ValidationSeverity severity = ValidationSeverity::Info;
    std::string    detail;
    std::string    remediation;

    [[nodiscard]] bool isBlocking() const noexcept {
        return status == ValidationStatus::Failed || severity == ValidationSeverity::Error;
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// Immutable snapshot consumed by the GUI to render the splash screen.
// ─────────────────────────────────────────────────────────────────────────────
struct SplashViewModel {
    std::string appName    = "SHT";
    std::string appVersion = "1.0.0";
    OperatingMode mode     = OperatingMode::Games;

    std::vector<SplashCheckItem> checks;

    bool  isValidating    = false;
    float progress        = 0.0f;   // 0.0 – 1.0

    bool  hasBlockingIssues = false;
    int   warningCount      = 0;
    std::string statusMessage;       // One-line summary for display.
};

// ─────────────────────────────────────────────────────────────────────────────
// SplashPresenter
//
// Runs the DependencyValidator, builds the SplashViewModel and sends the
// appropriate event to the AppStateMachine.
//
// The GUI owns the presenter and calls runValidation() once the splash screen
// is visible.  It observes viewModelChanged to redraw.
// ─────────────────────────────────────────────────────────────────────────────
class SplashPresenter {
public:
    using ViewModelChanged = std::function<void(const SplashViewModel&)>;

    SplashPresenter(AppStateMachine&    stateMachine,
                    const AppConfig&    config,
                    const DeviceManager& deviceManager);

    // Register a callback that fires whenever the view model changes.
    void onViewModelChanged(ViewModelChanged cb) { onChange_ = std::move(cb); }

    // Execute all validation checks synchronously.
    // Posts ValidationStarted before running and ValidationPassed /
    // ValidationFailed to the state machine when done.
    void runValidation(OperatingMode mode);
    bool runValidationAsync(OperatingMode mode);
    [[nodiscard]] bool isValidationRunning() const noexcept;

    // Read the last built view model (safe to call from the render thread).
    [[nodiscard]] const SplashViewModel& viewModel() const noexcept { return vm_; }
    [[nodiscard]] const ValidationReport& lastReport() const noexcept { return lastReport_; }
    [[nodiscard]] bool hasLastReport() const noexcept { return hasLastReport_; }

private:
    AppStateMachine&     sm_;
    const AppConfig&     config_;
    const DeviceManager& deviceMgr_;
    DependencyValidator  validator_;
    SplashViewModel      vm_;
    ValidationReport     lastReport_;
    bool                 hasLastReport_ = false;
    std::atomic<bool>    validationRunning_{false};
    std::future<void>    asyncTask_;
    ViewModelChanged     onChange_;

    // Build checks from a ValidationReport and update vm_.
    void applyReport(const ValidationReport& report, OperatingMode mode);

    void notify() {
        if (onChange_) onChange_(vm_);
    }
};

} // namespace sht
