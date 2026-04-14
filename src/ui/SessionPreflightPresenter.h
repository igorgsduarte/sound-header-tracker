#pragma once

#include "app/AppServices.h"
#include "app/Config.h"
#include "app/GameModeReadiness.h"
#include "app/VirtualDeviceValidator.h"
#include "audio/DeviceManager.h"

#include <functional>
#include <string>
#include <vector>

namespace usa {

// ─────────────────────────────────────────────────────────────────────────────
// SessionPreflightPresenter (F4-G5)
//
// Runs a per-component preflight check before the user starts a Games-mode
// session.  Results are expressed as a list of PreflightCheckItems with a
// go/no-go verdict.
//
// The presenter is intentionally stateless between invocations — call run()
// each time the user opens the preflight panel or presses "Retry".
// ─────────────────────────────────────────────────────────────────────────────

enum class PreflightStatus {
    Pass,
    Warning,
    Fail,
};

struct PreflightCheckItem {
    std::string     componentId;   // machine-readable, e.g. "tracker"
    std::string     label;         // human-readable, e.g. "Head Tracker"
    PreflightStatus status         = PreflightStatus::Fail;
    std::string     detail;        // one-line description of the result
    std::string     remediation;   // shown only on Warning/Fail
    std::string     installCommand; // optional: package manager command to install the dependency
    bool            required       = true;  // false = warning only, won't block launch
};

struct SessionPreflightViewModel {
    std::vector<PreflightCheckItem> items;

    bool        canLaunch = false;  // true when all required items pass
    std::string verdict;            // e.g. "Ready to start session" or "3 issues found"
};

class SessionPreflightPresenter {
public:
    using OnReady = std::function<void(const SessionPreflightViewModel&)>;

    SessionPreflightPresenter(const AppConfig&    config,
                               const DeviceManager& deviceManager,
                               IAppServices&        services);

    void onReady(OnReady cb) { onReadyCb_ = std::move(cb); }

    // Run all preflight checks and notify the UI.
    void run();

    [[nodiscard]] const SessionPreflightViewModel& viewModel() const noexcept { return vm_; }

private:
    const AppConfig&     config_;
    const DeviceManager& deviceMgr_;
    IAppServices&        services_;
    OnReady              onReadyCb_;
    SessionPreflightViewModel vm_;

    static PreflightCheckItem checkFromReadiness(const std::string& id,
                                                  const std::string& label,
                                                  bool               ready,
                                                  const std::string& detail,
                                                  const std::string& remediation,
                                                  bool               required);

    void notify() { if (onReadyCb_) onReadyCb_(vm_); }
};

} // namespace usa
