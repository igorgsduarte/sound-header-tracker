#include "app/Bootstrap.h"

#include "app/Config.h"
#include "app/OperatingMode.h"
#include "app/RuntimeContract.h"
#include "app/Validation.h"
#include "ui/AppController.h"
#include "ui/AppStateMachine.h"
#include "ui/SetupWizardPresenter.h"
#include "ui/SplashPresenter.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

namespace {
std::atomic<bool> gRunning{true};
}

namespace sht {

namespace {

void renderSplash(const SplashViewModel& vm) {
    if (vm.isValidating) {
        std::fprintf(stderr, "[splash] checking... %.0f%%\n", vm.progress * 100.0f);
        return;
    }

    std::fprintf(stderr, "\n[splash] %s %s  mode=%s\n",
                 vm.appName.c_str(),
                 vm.appVersion.c_str(),
                 toString(vm.mode));

    for (const auto& check : vm.checks) {
        const char* tag =
            check.status == ValidationStatus::Passed  ? "[pass]" :
            check.status == ValidationStatus::Warning ? "[warn]" : "[fail]";
        std::fprintf(stderr, "  %s  %s\n", tag, check.label.c_str());
        if (!check.detail.empty())
            std::fprintf(stderr, "         detail: %s\n", check.detail.c_str());
        if (!check.remediation.empty() && check.isBlocking())
            std::fprintf(stderr, "         fix:    %s\n", check.remediation.c_str());
    }

    std::fprintf(stderr, "  --> %s\n\n", vm.statusMessage.c_str());
}

} // namespace

int runBootstrap(const BootstrapOptions& options) {
    gRunning.store(true, std::memory_order_release);
    if (options.describeRuntime) {
        printRuntimeContract(stdout);
        return 0;
    }

    const ConfigLoadResult configResult = loadAppConfig(options.configPath);
    if (configResult.report.hasBlockingIssues()) {
        if (!options.guiFirst) {
            printValidationReport(configResult.report);
        }
        return 1;
    }

    AppStateMachine sm;
    AppController ctrl(sm, configResult.config, options.configPath);

    if (!options.guiFirst && configResult.config.app.debugLogging) {
        sm.onStateChange([](AppState from, AppState to, AppEvent event) {
            std::fprintf(stderr, "[app] %s -> %s  (event: %s)\n",
                         toString(from), toString(to), toString(event));
        });
    }

    if (!ctrl.initialise()) {
        if (!options.guiFirst) std::fprintf(stderr, "[main] Initialisation failed\n");
        return 1;
    }

    ctrl.loadStartupProfile();

    const auto profileOpt = ctrl.activeProfile();
    if (!profileOpt.has_value()) {
        if (!options.guiFirst) std::fprintf(stderr, "[main] No active profile\n");
        return 1;
    }
    const OperatingMode mode = profileOpt->mode;

    if (options.validateOnly) {
        ValidationReport vr = configResult.report;
        appendValidationReport(vr, ctrl.validateForMode(mode));
        if (!options.guiFirst) {
            printValidationReport(vr);
            if (!vr.hasBlockingIssues()) {
                std::fprintf(stderr, "[main] Startup validation passed\n");
            }
        }
        return vr.hasBlockingIssues() ? 1 : 0;
    }

    SplashPresenter splash(sm, configResult.config, ctrl.deviceManager());
    if (!options.guiFirst) {
        splash.onViewModelChanged([](const SplashViewModel& vm) { renderSplash(vm); });
    }
    splash.runValidation(mode);

    switch (sm.currentState()) {
        case AppState::Dashboard: {
            // GUI-first: leave the engine stopped; the user activates it via the
            // processing toggle button in the dashboard.
            // CLI: auto-start for backward-compatible automation/scripting.
            if (!options.guiFirst) {
                if (!ctrl.startPipeline()) {
                    std::fprintf(stderr, "[main] Pipeline start failed\n");
                    return 1;
                }
                std::fprintf(stderr, "[main] SHT running.  Press Ctrl-C to stop.\n");
            }

            const bool debugLog = configResult.config.app.debugLogging && !options.guiFirst;
            while (gRunning.load(std::memory_order_acquire)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                if (debugLog) {
                    const PipelineStatus ps = ctrl.pipelineStatus();
                    std::fprintf(stderr,
                                 "[diag] mode=%s  running=%s  tracker=%s  callback=%.3f ms\n",
                                 toString(mode),
                                 ps.running ? "yes" : "no",
                                 ps.trackerActive ? "active" : "off",
                                 ps.lastCallbackMs);
                }
                if (options.guiFirst) break;
            }
            ctrl.stopPipeline();
            return 0;
        }

        case AppState::GuidedSetup: {
            SetupWizardPresenter wizard(sm, configResult.config, ctrl.deviceManager(), mode);
            (void)wizard;

            const ValidationReport& vr = splash.hasLastReport()
                ? splash.lastReport()
                : ctrl.validateForMode(mode);
            if (!options.guiFirst) {
                printValidationReport(vr);
                std::fprintf(stderr,
                    "[main] Setup required — fix the issues above, then re-run.\n"
                    "       Config: %s\n",
                    options.configPath.c_str());
            }
            return 1;
        }

        case AppState::SafeMode:
            if (!options.guiFirst) std::fprintf(stderr, "[main] Safe mode — cannot start the pipeline.\n");
            return 1;

        default:
            if (!options.guiFirst) {
                std::fprintf(stderr, "[main] Unexpected state after validation: %s\n",
                             toString(sm.currentState()));
            }
            return 1;
    }
}

void requestBootstrapStop() noexcept {
    gRunning.store(false, std::memory_order_release);
}

} // namespace sht
