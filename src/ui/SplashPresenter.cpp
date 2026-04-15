#include "ui/SplashPresenter.h"

namespace sht {

SplashPresenter::SplashPresenter(AppStateMachine&     stateMachine,
                                 const AppConfig&     config,
                                 const DeviceManager& deviceManager)
    : sm_(stateMachine)
    , config_(config)
    , deviceMgr_(deviceManager)
{}

void SplashPresenter::runValidation(OperatingMode mode) {
    if (validationRunning_.exchange(true, std::memory_order_acq_rel)) {
        return;
    }

    vm_            = SplashViewModel{};
    vm_.mode       = mode;
    vm_.isValidating = true;
    vm_.progress   = 0.0f;
    vm_.statusMessage = "Checking environment…";
    notify();

    sm_.send(AppEvent::ValidationStarted);

    vm_.progress = 0.3f;
    notify();

    const ValidationReport report =
        validator_.validateStartup(config_, deviceMgr_, mode);
    lastReport_ = report;
    hasLastReport_ = true;

    vm_.progress = 0.9f;
    applyReport(report, mode);

    vm_.isValidating = false;
    vm_.progress = 1.0f;

    if (vm_.hasBlockingIssues) {
        vm_.statusMessage = "Setup required before continuing.";
        notify();
        sm_.send(AppEvent::ValidationFailed);
    } else {
        vm_.statusMessage = vm_.warningCount > 0
            ? "Ready — some optional components are missing."
            : "All checks passed.";
        notify();
        sm_.send(AppEvent::ValidationPassed);
    }

    validationRunning_.store(false, std::memory_order_release);
}

bool SplashPresenter::runValidationAsync(OperatingMode mode) {
    if (validationRunning_.exchange(true, std::memory_order_acq_rel)) {
        return false;
    }
    if (asyncTask_.valid()) {
        asyncTask_.wait();
    }
    asyncTask_ = std::async(std::launch::async, [this, mode] {
        vm_            = SplashViewModel{};
        vm_.mode       = mode;
        vm_.isValidating = true;
        vm_.progress   = 0.0f;
        vm_.statusMessage = "Checking environment…";
        notify();

        sm_.send(AppEvent::ValidationStarted);

        vm_.progress = 0.3f;
        notify();

        const ValidationReport report =
            validator_.validateStartup(config_, deviceMgr_, mode);
        lastReport_ = report;
        hasLastReport_ = true;

        vm_.progress = 0.9f;
        applyReport(report, mode);

        vm_.isValidating = false;
        vm_.progress = 1.0f;

        if (vm_.hasBlockingIssues) {
            vm_.statusMessage = "Setup required before continuing.";
            notify();
            sm_.send(AppEvent::ValidationFailed);
        } else {
            vm_.statusMessage = vm_.warningCount > 0
                ? "Ready — some optional components are missing."
                : "All checks passed.";
            notify();
            sm_.send(AppEvent::ValidationPassed);
        }
        validationRunning_.store(false, std::memory_order_release);
    });
    return true;
}

bool SplashPresenter::isValidationRunning() const noexcept {
    return validationRunning_.load(std::memory_order_acquire);
}

void SplashPresenter::applyReport(const ValidationReport& report, OperatingMode mode) {
    vm_.checks.clear();
    vm_.hasBlockingIssues = false;
    vm_.warningCount      = 0;

    for (const auto& issue : report.issues) {
        SplashCheckItem item;
        item.label       = issue.summary;
        item.component   = issue.component;
        item.status      = issue.status;
        item.severity    = issue.severity;
        item.detail      = issue.detail;
        item.remediation = issue.remediation;

        if (item.isBlocking()) {
            vm_.hasBlockingIssues = true;
        } else if (issue.status == ValidationStatus::Warning ||
                   issue.severity == ValidationSeverity::Warning) {
            ++vm_.warningCount;
        }

        vm_.checks.push_back(std::move(item));
    }

    // Insert synthetic "all clear" items for components that passed with
    // no explicit check entry, so the checklist always shows something.
    const bool hasAudio   = [&] {
        for (const auto& c : vm_.checks) if (c.component == "audio")   return true;
        return false;
    }();
    const bool hasTracker = [&] {
        for (const auto& c : vm_.checks) if (c.component == "tracker") return true;
        return false;
    }();
    const bool hasConfig  = [&] {
        for (const auto& c : vm_.checks) if (c.component == "config")  return true;
        return false;
    }();

    if (!hasConfig) {
        vm_.checks.insert(vm_.checks.begin(), {
            "Configuration", "config", ValidationStatus::Passed,
            ValidationSeverity::Info, "", ""
        });
    }
    if (!hasAudio) {
        vm_.checks.insert(vm_.checks.begin() + 1, {
            "Audio devices", "audio", ValidationStatus::Passed,
            ValidationSeverity::Info, "", ""
        });
    }
    if (!hasTracker && mode == OperatingMode::Games) {
        vm_.checks.push_back({
            "Head tracker (OpenTrack)", "tracker", ValidationStatus::Passed,
            ValidationSeverity::Info, "", ""
        });
    }
}

} // namespace sht
