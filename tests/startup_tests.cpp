#include <cstdio>

#include "app/Config.h"
#include "app/ASIODriverValidator.h"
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

// ─────────────────────────────────────────────────────────────────────────────
// Device validation — Onda 8.1
// ─────────────────────────────────────────────────────────────────────────────

static void test_devicesConfigured_rejects_invalid_device_index() {
    // When an out-of-range device index is explicitly selected on the DeviceManager
    // (not just stored in config), devicesConfigured() must return false because
    // findDevice() won't find it in an empty list.
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    AppController ctrl(sm, config, "");

    // DeviceManager starts at -1 (default device → always acceptable).
    EXPECT_TRUE(ctrl.devicesConfigured());

    // Explicitly select an out-of-range index: must fail because no such device
    // exists in the (un-initialised, empty) device list.
    ctrl.deviceManager().selectOutput(999);
    EXPECT_TRUE(!ctrl.devicesConfigured());

    // enableProcessing must also be blocked with an invalid device.
    EXPECT_TRUE(!ctrl.enableProcessing());
}

static void test_minus_one_device_index_is_always_valid() {
    // DeviceManager at -1 means "use system default" — always acceptable.
    // This is the expected state before the user explicitly selects a device.
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    config.engine.inputDevice  = -1;
    config.engine.outputDevice = -1;
    AppController ctrl(sm, config, "");
    // -1 is the default-device sentinel → devicesConfigured() is true.
    EXPECT_TRUE(ctrl.devicesConfigured());
}

static void test_tracker_failure_does_not_block_validation() {
    // Validation should not be blocked solely because the tracker host is unreachable.
    // The tracker is non-fatal; the mode validates on audio devices / channels only.
    AppStateMachine sm;
    AppConfig config = makeDefaultConfig();
    config.engine.trackerHost = "192.0.2.0"; // TEST-NET — unreachable
    config.engine.trackerPort = 9999;
    DeviceManager dm;

    SplashPresenter splash(sm, config, dm);
    splash.runValidation(OperatingMode::Music);

    // Validation result must reflect audio issues, not tracker failure.
    EXPECT_TRUE(splash.hasLastReport());
    // Tracker issues are non-blocking — should not prevent the app from running
    // in Music mode when audio devices are otherwise acceptable.
    const auto& issues = splash.lastReport().issues;
    for (const auto& issue : issues) {
        // Tracker issues must never be Blocking severity.
        if (issue.component == "tracker") {
            EXPECT_TRUE(issue.severity != ValidationSeverity::Error);
        }
    }
}

static void test_config_safe_defaults_use_minus_one_devices() {
    // Regression: config.json must not ship with hardcoded device indices.
    // exclusiveOutput defaults to true to prevent WASAPI loopback feedback.
    const AppConfig defaults = makeDefaultConfig();
    EXPECT_TRUE(defaults.engine.inputDevice  == -1);
    EXPECT_TRUE(defaults.engine.outputDevice == -1);
    EXPECT_TRUE(defaults.engine.exclusiveOutput);
}

static void test_return_to_center_defaults() {
    // Smooth return-to-centre timings must have sensible defaults.
    const AppConfig defaults = makeDefaultConfig();
    EXPECT_TRUE(defaults.engine.lossTimeoutMs    == 500.0);
    EXPECT_TRUE(defaults.engine.returnToNeutralMs == 1500.0);
}

static void test_app_preferences_defaults() {
    // App preferences: minimize-to-tray on, start-with-OS off, hotkeys enabled.
    const AppConfig defaults = makeDefaultConfig();
    EXPECT_TRUE(defaults.app.minimizeToTray == true);
    EXPECT_TRUE(defaults.app.startWithOS    == false);
    EXPECT_TRUE(defaults.app.hotkeys.hotkeysEnabled == true);
    // Default VK codes: F9=0x78, F10=0x79, F11=0x7A
    EXPECT_TRUE(defaults.app.hotkeys.vkToggleProcessing == 0x78);
    EXPECT_TRUE(defaults.app.hotkeys.vkToggleTracking   == 0x79);
    EXPECT_TRUE(defaults.app.hotkeys.vkZeroTracker      == 0x7A);
}

static void test_asio_instantiation_validator_missing_driver_fails() {
    ASIODriverValidator validator;
    const ValidationReport report =
        validator.validateInstantiation("NonExistentASIODriver_SHT_Test");
    EXPECT_TRUE(report.hasBlockingIssues());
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

    // Device validation and tracker failure tests (Onda 8.1)
    test_devicesConfigured_rejects_invalid_device_index();
    test_minus_one_device_index_is_always_valid();
    test_tracker_failure_does_not_block_validation();
    test_config_safe_defaults_use_minus_one_devices();
    test_return_to_center_defaults();
    test_app_preferences_defaults();
    test_asio_instantiation_validator_missing_driver_fails();

    std::fprintf(stdout,
                 "[startup_tests] passed=%d failed=%d\n",
                 gTestsPassed, gTestsFailed);
    return gTestsFailed == 0 ? 0 : 1;
}
