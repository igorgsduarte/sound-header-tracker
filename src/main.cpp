#include "app/Config.h"
#include "app/OperatingMode.h"
#include "app/RuntimeContract.h"
#include "app/Validation.h"
#include "ui/AppController.h"
#include "ui/AppStateMachine.h"
#include "ui/SplashPresenter.h"

#include <atomic>
#include <csignal>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

// ─────────────────────────────────────────────────────────────────────────────
// Graceful shutdown on Ctrl-C
// ─────────────────────────────────────────────────────────────────────────────
static std::atomic<bool> gRunning{true};

static void handleSignal(int /*sig*/) {
    gRunning.store(false, std::memory_order_release);
}

// ─────────────────────────────────────────────────────────────────────────────

namespace {

struct CliOptions {
    std::string configPath = "../config/config.json";
    bool validateOnly = false;
    bool describeRuntime = false;
};

void printUsage(const char* argv0) {
    std::fprintf(stdout,
                 "Usage: %s [--validate-only] [--describe-runtime] [config.json]\n",
                 argv0);
}

CliOptions parseArgs(int argc, char* argv[]) {
    CliOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--validate-only") {
            options.validateOnly = true;
            continue;
        }
        if (arg == "--describe-runtime") {
            options.describeRuntime = true;
            continue;
        }
        if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            std::exit(0);
        }
        options.configPath = arg;
    }
    return options;
}

// Text renderer for the SplashViewModel — called on every view-model change.
void renderSplash(const sht::SplashViewModel& vm) {
    if (vm.isValidating) {
        std::fprintf(stderr, "[splash] checking... %.0f%%\n",
                     vm.progress * 100.0f);
        return;
    }

    std::fprintf(stderr, "\n[splash] %s %s  mode=%s\n",
                 vm.appName.c_str(),
                 vm.appVersion.c_str(),
                 sht::toString(vm.mode));

    for (const auto& check : vm.checks) {
        const char* tag =
            check.status == sht::ValidationStatus::Passed  ? "[pass]" :
            check.status == sht::ValidationStatus::Warning ? "[warn]" : "[fail]";
        std::fprintf(stderr, "  %s  %s\n", tag, check.label.c_str());
        if (!check.detail.empty())
            std::fprintf(stderr, "         detail: %s\n", check.detail.c_str());
        if (!check.remediation.empty() && check.isBlocking())
            std::fprintf(stderr, "         fix:    %s\n", check.remediation.c_str());
    }

    std::fprintf(stderr, "  --> %s\n\n", vm.statusMessage.c_str());
}

} // namespace

// ─────────────────────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    std::signal(SIGINT,  handleSignal);
    std::signal(SIGTERM, handleSignal);

    const CliOptions options = parseArgs(argc, argv);
    if (options.describeRuntime) {
        sht::printRuntimeContract(stdout);
        return 0;
    }

    const sht::ConfigLoadResult configResult = sht::loadAppConfig(options.configPath);

    // Config-level blocking issues (malformed JSON, bad schema) are fatal.
    // A missing file is only a warning — the app continues with built-in defaults.
    if (configResult.report.hasBlockingIssues()) {
        sht::printValidationReport(configResult.report);
        return 1;
    }

    // ── Bootstrap the UI layer ─────────────────────────────────────────────
    sht::AppStateMachine sm;
    sht::AppController   ctrl(sm, configResult.config, options.configPath);

    sm.onStateChange([](sht::AppState from, sht::AppState to, sht::AppEvent event) {
        std::fprintf(stderr, "[app] %s -> %s  (event: %s)\n",
                     sht::toString(from), sht::toString(to), sht::toString(event));
    });

    if (!ctrl.initialise()) {
        std::fprintf(stderr, "[main] Initialisation failed\n");
        return 1;
    }

    ctrl.loadStartupProfile();

    const auto profileOpt = ctrl.activeProfile();
    if (!profileOpt.has_value()) {
        std::fprintf(stderr, "[main] No active profile\n");
        return 1;
    }
    const sht::OperatingMode mode = profileOpt->mode;

    // ── --validate-only path ───────────────────────────────────────────────
    if (options.validateOnly) {
        sht::ValidationReport vr = configResult.report;
        sht::appendValidationReport(vr, ctrl.validateForMode(mode));
        sht::printValidationReport(vr);
        if (!vr.hasBlockingIssues())
            std::fprintf(stderr, "[main] Startup validation passed\n");
        return vr.hasBlockingIssues() ? 1 : 0;
    }

    // ── Splash screen — runs validation and drives the state machine ───────
    sht::SplashPresenter splash(sm, configResult.config, ctrl.deviceManager());
    splash.onViewModelChanged([](const sht::SplashViewModel& vm) {
        renderSplash(vm);
    });

    splash.runValidation(mode);

    // ── Branch on state machine outcome ────────────────────────────────────
    switch (sm.currentState()) {
        case sht::AppState::Dashboard: {
            if (!ctrl.startPipeline()) {
                std::fprintf(stderr, "[main] Pipeline start failed\n");
                return 1;
            }
            std::fprintf(stderr, "[main] SHT running.  Press Ctrl-C to stop.\n");

            const bool debugLog = configResult.config.app.debugLogging;
            while (gRunning.load(std::memory_order_acquire)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));

                if (debugLog) {
                    const sht::PipelineStatus ps = ctrl.pipelineStatus();
                    std::fprintf(stderr,
                                 "[diag] mode=%s  running=%s  tracker=%s  callback=%.3f ms\n",
                                 sht::toString(mode),
                                 ps.running ? "yes" : "no",
                                 ps.trackerActive ? "active" : "off",
                                 ps.lastCallbackMs);
                }
            }

            std::fprintf(stderr, "\n[main] Shutting down...\n");
            ctrl.stopPipeline();
            return 0;
        }

        case sht::AppState::GuidedSetup: {
            // The splash already printed each failing check; add a clear summary line.
            const sht::ValidationReport vr = ctrl.validateForMode(mode);
            sht::printValidationReport(vr);
            std::fprintf(stderr,
                "[main] Setup required — fix the issues above, then re-run.\n"
                "       Config: %s\n",
                options.configPath.c_str());
            return 1;
        }

        case sht::AppState::SafeMode: {
            std::fprintf(stderr, "[main] Safe mode — cannot start the pipeline.\n");
            return 1;
        }

        default: {
            std::fprintf(stderr, "[main] Unexpected state after validation: %s\n",
                         sht::toString(sm.currentState()));
            return 1;
        }
    }
}
