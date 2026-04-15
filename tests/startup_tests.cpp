#include <cstdio>

#include "app/Config.h"
#include "audio/DeviceManager.h"
#include "ui/AppController.h"
#include "ui/AppStateMachine.h"
#include "ui/SetupWizardPresenter.h"
#include "ui/SplashPresenter.h"

using namespace sht;

static int gTestsPassed = 0;
static int gTestsFailed = 0;

#define EXPECT_TRUE(cond)                                                   \
    do {                                                                    \
        if (cond) {                                                         \
            ++gTestsPassed;                                                 \
        } else {                                                            \
            ++gTestsFailed;                                                 \
            std::fprintf(stderr, "FAIL  %s:%d  %s\n",                      \
                         __FILE__, __LINE__, #cond);                        \
        }                                                                   \
    } while (false)

static void test_state_machine_transitions() {
    AppStateMachine sm;
    EXPECT_TRUE(sm.currentState() == AppState::Splash);
    EXPECT_TRUE(sm.send(AppEvent::ValidationStarted));
    EXPECT_TRUE(sm.currentState() == AppState::Validating);
    EXPECT_TRUE(sm.send(AppEvent::ValidationFailed));
    EXPECT_TRUE(sm.currentState() == AppState::GuidedSetup);
    EXPECT_TRUE(sm.send(AppEvent::SetupCompleted));
    EXPECT_TRUE(sm.currentState() == AppState::Validating);
    EXPECT_TRUE(sm.send(AppEvent::ValidationPassed));
    EXPECT_TRUE(sm.currentState() == AppState::Dashboard);
}

static void test_splash_caches_validation_report() {
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    DeviceManager dm; // empty list -> blocking issue

    SplashPresenter splash(sm, config, dm);
    splash.runValidation(OperatingMode::Games);

    EXPECT_TRUE(splash.hasLastReport());
    EXPECT_TRUE(!splash.lastReport().issues.empty());
    EXPECT_TRUE(sm.currentState() == AppState::GuidedSetup);
}

static void test_wizard_completion_reenters_validation() {
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    DeviceManager dm;
    SetupWizardPresenter wizard(sm, config, dm, OperatingMode::Games);

    EXPECT_TRUE(sm.currentState() == AppState::Splash);
    EXPECT_TRUE(sm.send(AppEvent::ValidationStarted));
    EXPECT_TRUE(sm.send(AppEvent::ValidationFailed));
    EXPECT_TRUE(sm.currentState() == AppState::GuidedSetup);

    wizard.finish();
    EXPECT_TRUE(sm.currentState() == AppState::Validating);
}

// ─────────────────────────────────────────────────────────────────────────────
// Processing toggle
// ─────────────────────────────────────────────────────────────────────────────

static void test_processing_toggle_requires_devices() {
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    AppController ctrl(sm, config, "");
    // initialise() not called → no devices selected (indices stay -1)

    EXPECT_TRUE(!ctrl.isProcessingEnabled());

    // enableProcessing must be blocked when no devices are configured
    EXPECT_TRUE(!ctrl.enableProcessing());
    EXPECT_TRUE(!ctrl.isProcessingEnabled());

    // disableProcessing is always safe to call
    ctrl.disableProcessing();
    EXPECT_TRUE(!ctrl.isProcessingEnabled());
}

int main() {
    test_state_machine_transitions();
    test_splash_caches_validation_report();
    test_wizard_completion_reenters_validation();
    test_processing_toggle_requires_devices();

    std::fprintf(stdout,
                 "[startup_tests] passed=%d failed=%d\n",
                 gTestsPassed, gTestsFailed);
    return gTestsFailed == 0 ? 0 : 1;
}
