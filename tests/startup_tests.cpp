#include <cstdio>

#include "app/Config.h"
#include "audio/DeviceManager.h"
#include "ui/AppController.h"
#include "ui/AppStateMachine.h"
#include "ui/SetupWizardPresenter.h"
#include "ui/SpatialRadarViewModel.h"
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

static void test_apply_config_delta_updates_active_profile() {
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    config.activeProfileId = "default-games";
    AppController ctrl(sm, config, "");

    EXPECT_TRUE(ctrl.loadStartupProfile());
    EXPECT_TRUE(ctrl.activeProfile().has_value());

    ctrl.applyConfigDelta(3, 4, "127.0.0.1", 5555, "custom-hrtf", false);

    const auto profile = ctrl.activeProfile();
    EXPECT_TRUE(profile.has_value());
    EXPECT_TRUE(profile->audio.inputDevice == 3);
    EXPECT_TRUE(profile->audio.outputDevice == 4);
    EXPECT_TRUE(profile->audio.hrtfPath == "custom-hrtf");
    EXPECT_TRUE(profile->tracker.host == "127.0.0.1");
    EXPECT_TRUE(profile->tracker.port == 5555);
    EXPECT_TRUE(!profile->tracker.enabled);
}

// ─────────────────────────────────────────────────────────────────────────────
// Spatial radar visualization
// ─────────────────────────────────────────────────────────────────────────────

static void test_spatial_radar_enabled_by_default() {
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    AppController ctrl(sm, config, "");

    // Radar should be enabled by default
    EXPECT_TRUE(ctrl.isSpatialRadarEnabled());
}

static void test_spatial_radar_toggle() {
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    AppController ctrl(sm, config, "");

    // Initially enabled
    EXPECT_TRUE(ctrl.isSpatialRadarEnabled());

    // Disable
    ctrl.setSpatialRadarEnabled(false);
    EXPECT_TRUE(!ctrl.isSpatialRadarEnabled());

    // Re-enable
    ctrl.setSpatialRadarEnabled(true);
    EXPECT_TRUE(ctrl.isSpatialRadarEnabled());
}

static void test_spatial_radar_snapshot_disabled_returns_empty() {
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    AppController ctrl(sm, config, "");

    // Disable radar
    ctrl.setSpatialRadarEnabled(false);

    // Snapshot should indicate disabled state
    SpatialRadarViewModel snap = ctrl.spatialRadarSnapshot();
    EXPECT_TRUE(!snap.enabled);
    EXPECT_TRUE(snap.sources.empty());
}

static void test_spatial_radar_snapshot_enabled_without_pipeline() {
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    AppController ctrl(sm, config, "");

    // Radar enabled but no pipeline running
    ctrl.setSpatialRadarEnabled(true);

    SpatialRadarViewModel snap = ctrl.spatialRadarSnapshot();
    EXPECT_TRUE(snap.enabled);
    EXPECT_TRUE(!snap.hasValidTracker);
    EXPECT_TRUE(snap.sources.empty());
}

static void test_spatial_source_info_default_values() {
    SpatialSourceInfo src;
    EXPECT_TRUE(src.azimuthDeg == 0.0f);
    EXPECT_TRUE(src.elevationDeg == 0.0f);
    EXPECT_TRUE(src.intensity == 0.0f);
    EXPECT_TRUE(src.colorRGBA == 0xFFFFFFFF);
}

static void test_spatial_radar_add_source_limit() {
    SpatialRadarViewModel vm;

    // Add up to the limit
    for (std::size_t i = 0; i < kMaxRadarSources; ++i) {
        EXPECT_TRUE(vm.addSource(SpatialSourceInfo{static_cast<float>(i), 0.0f, 0.5f, 0xFF0000FF}));
    }
    EXPECT_TRUE(vm.sources.size() == kMaxRadarSources);

    // Adding beyond the limit should fail
    EXPECT_TRUE(!vm.addSource(SpatialSourceInfo{999.0f, 0.0f, 0.5f, 0xFF0000FF}));
    EXPECT_TRUE(vm.sources.size() == kMaxRadarSources);
}

int main() {
    test_state_machine_transitions();
    test_splash_caches_validation_report();
    test_wizard_completion_reenters_validation();
    test_processing_toggle_requires_devices();
    test_apply_config_delta_updates_active_profile();

    // Spatial radar tests
    test_spatial_radar_enabled_by_default();
    test_spatial_radar_toggle();
    test_spatial_radar_snapshot_disabled_returns_empty();
    test_spatial_radar_snapshot_enabled_without_pipeline();
    test_spatial_source_info_default_values();
    test_spatial_radar_add_source_limit();

    std::fprintf(stdout,
                 "[startup_tests] passed=%d failed=%d\n",
                 gTestsPassed, gTestsFailed);
    return gTestsFailed == 0 ? 0 : 1;
}
