// pipeline_tests.cpp — Onda 8.2
//
// Tests for GameModePipeline and MusicModePipeline with invalid audio configs.
// These tests exercise prepare() without a real PortAudio device, verifying that
// failures return false rather than crashing or producing silent errors.

#include <cstdio>

#include "app/Config.h"
#include "app/ProfileModel.h"
#include "audio/ASIOBackend.h"
#include "audio/AudioEngine.h"
#include "audio/BRTContext.h"
#include "audio/DeviceManager.h"
#include "pipeline/GameModePipeline.h"
#include "pipeline/MusicModePipeline.h"

using namespace sht;

static int gTestsPassed = 0;
static int gTestsFailed = 0;

#define EXPECT_TRUE(cond)                                                 \
    do {                                                                  \
        if (cond) {                                                       \
            ++gTestsPassed;                                               \
        } else {                                                          \
            ++gTestsFailed;                                               \
            std::fprintf(stderr, "FAIL  %s:%d  %s\n",                    \
                         __FILE__, __LINE__, #cond);                      \
        }                                                                 \
    } while (false)

// ─────────────────────────────────────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────────────────────────────────────

static AppProfile makeGameProfile() {
    AppProfile p;
    p.id   = "test-game";
    p.name = "Test Game";
    p.mode = OperatingMode::Games;
    p.audio.inputChannels  = 8;   // required for 7.1 mode
    p.audio.outputChannels = 2;
    p.audio.sampleRate     = 48000.0;
    p.audio.bufferSize     = 64;
    // Invalid device indices — PortAudio will reject these.
    p.audio.inputDevice    = 999;
    p.audio.outputDevice   = 999;
    p.audio.exclusiveOutput = false;
    p.tracker.host  = "127.0.0.1";
    p.tracker.port  = 14242; // non-conflicting test port
    p.tracker.enabled = false;
    return p;
}

static AppProfile makeGameStatusProbeProfile() {
    AppProfile p = makeGameProfile();
    p.id = "test-game-status";
    p.audio.inputDevice = -1;
    p.audio.outputDevice = -1;
    // Force AudioEngine::open() to fail before touching real hardware while still
    // populating runtime BRT availability in status().
    p.audio.outputChannels = 3;
    return p;
}

static AppProfile makeMusicProfile(int inputChannels) {
    AppProfile p;
    p.id   = "test-music";
    p.name = "Test Music";
    p.mode = OperatingMode::Music;
    p.audio.inputChannels  = inputChannels;
    p.audio.outputChannels = 2;
    p.audio.sampleRate     = 48000.0;
    p.audio.bufferSize     = 64;
    // Invalid device indices — PortAudio will reject these.
    p.audio.inputDevice    = 998;
    p.audio.outputDevice   = 998;
    p.audio.exclusiveOutput = false;
    p.tracker.host  = "127.0.0.1";
    p.tracker.port  = 14243;
    p.tracker.enabled = false;
    return p;
}

static AppProfile makeMusicStatusProbeProfile() {
    AppProfile p = makeMusicProfile(2);
    p.id = "test-music-status";
    p.audio.inputDevice = -1;
    p.audio.outputDevice = -1;
    // Force AudioEngine::open() to fail before touching real hardware while still
    // populating runtime BRT availability in status().
    p.audio.outputChannels = 3;
    return p;
}

static AppProfile makeASIOProfile() {
    AppProfile p = makeGameProfile();
    p.id   = "test-asio";
    p.name = "Test ASIO";
    p.audio.inputDevice    = -1;
    p.audio.outputDevice   = -1;
    p.audio.backend        = AudioBackend::ASIO;
    p.audio.asioDriverName = "NonExistentASIODriver_SHT_Test";
    return p;
}

// ─────────────────────────────────────────────────────────────────────────────
// ASIO backend tests
// ─────────────────────────────────────────────────────────────────────────────

static void test_asio_backend_enum_is_distinct_from_wasapi() {
    EXPECT_TRUE(AudioBackend::ASIO != AudioBackend::WASAPI);
}

static void test_asio_profile_has_asio_backend() {
    const AppProfile p = makeASIOProfile();
    EXPECT_TRUE(p.audio.backend == AudioBackend::ASIO);
    EXPECT_TRUE(!p.audio.asioDriverName.empty());
}

static void test_game_pipeline_asio_invalid_driver_returns_false() {
    // ASIO path with a driver that does not exist must fail gracefully (no crash,
    // no hang) and fall through to WASAPI which also fails (invalid device).
    GameModePipeline pipeline;
    DeviceManager    dm;
    const bool ok = pipeline.prepare(makeASIOProfile(), dm);
    EXPECT_TRUE(!ok);
    EXPECT_TRUE(!pipeline.isRunning());
    EXPECT_TRUE(!pipeline.lastError().empty());
}

static void test_asio_config_default_driver_name_is_flexasio() {
    // When no asioDriverName is set, AudioEngine defaults to "FlexASIO".
    // Verify via AudioConfig default construction.
    AudioConfig cfg;
    cfg.backend = AudioBackend::ASIO;
    // asioDriverName is empty → AudioEngine will use "FlexASIO"
    EXPECT_TRUE(cfg.asioDriverName.empty());
    EXPECT_TRUE(cfg.backend == AudioBackend::ASIO);
}

static void test_asio_backend_reports_runtime_status_on_open_failure() {
    ASIOBackend backend;
    ASIOStreamConfig cfg;
    cfg.driverName = "NonExistentASIODriver_SHT_Test";
    cfg.surround71Mode = true;

    const bool ok = backend.open(cfg);
    EXPECT_TRUE(!ok);

    const ASIOBRTRuntimeStatus s = backend.brtStatus();
    EXPECT_TRUE(s.available == BRTContext{}.isAvailable());
#ifndef SHT_HAS_ASIO
    EXPECT_TRUE(s.usingFallback);
    EXPECT_TRUE(!s.lastError.empty());
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
// GameModePipeline tests
// ─────────────────────────────────────────────────────────────────────────────

static void test_game_pipeline_prepare_invalid_device_returns_false() {
    GameModePipeline pipeline;
    DeviceManager    dm;
    // PortAudio must be initialised for Pa_OpenStream to be called.
    // Without Pa_Initialize the call fails gracefully — no crash.
    const bool ok = pipeline.prepare(makeGameProfile(), dm);
    // Device 999 does not exist → prepare() must return false.
    EXPECT_TRUE(!ok);
    EXPECT_TRUE(!pipeline.isRunning());
}

static void test_game_pipeline_start_without_prepare_returns_false() {
    GameModePipeline pipeline;
    // start() before prepare() must return false without crashing.
    EXPECT_TRUE(!pipeline.start());
    EXPECT_TRUE(!pipeline.isRunning());
}

static void test_game_pipeline_status_when_stopped() {
    GameModePipeline pipeline;
    const PipelineStatus s = pipeline.status();
    EXPECT_TRUE(!s.running);
    EXPECT_TRUE(!s.trackerActive);
    EXPECT_TRUE(!s.brtAvailable);
    EXPECT_TRUE(!s.brtActive);
    EXPECT_TRUE(!s.sofaLoaded);
    EXPECT_TRUE(!s.hrtfUsingFallback);
    EXPECT_TRUE(s.lastError.empty());
    EXPECT_TRUE(s.lastCallbackMs == 0.0);
    EXPECT_TRUE(s.dropoutCount == 0);
    EXPECT_TRUE(s.lastPacketGeneration == 0u);
}

static void test_game_pipeline_status_reports_brt_fields_after_open_attempt() {
    GameModePipeline pipeline;
    OpenTrackUDP      tracker;
    DeviceManager     dm;
    pipeline.setExternalTracker(&tracker);

    const bool ok = pipeline.prepare(makeGameStatusProbeProfile(), dm);
    EXPECT_TRUE(!ok);

    const PipelineStatus s = pipeline.status();
    const bool expectedBrtAvailable = BRTContext{}.isAvailable();
    EXPECT_TRUE(s.brtAvailable == expectedBrtAvailable);
    EXPECT_TRUE(!s.brtActive);
    EXPECT_TRUE(!s.sofaLoaded);
    EXPECT_TRUE(!s.hrtfUsingFallback);
    EXPECT_TRUE(s.lastError.empty());
    EXPECT_TRUE(!s.trackerActive);
    EXPECT_TRUE(s.lastPacketGeneration == 0u);
}

static void test_game_pipeline_wrong_input_channels_returns_false() {
    GameModePipeline pipeline;
    DeviceManager    dm;
    AppProfile p = makeGameProfile();
    // Games mode requires exactly 8 input channels.
    p.audio.inputChannels = 2; // wrong
    const bool ok = pipeline.prepare(p, dm);
    // AudioEngine::open() validates channels before Pa_OpenStream — must fail.
    EXPECT_TRUE(!ok);
}

// ─────────────────────────────────────────────────────────────────────────────
// MusicModePipeline tests
// ─────────────────────────────────────────────────────────────────────────────

static void test_music_pipeline_prepare_invalid_device_returns_false() {
    MusicModePipeline pipeline;
    DeviceManager     dm;
    const bool ok = pipeline.prepare(makeMusicProfile(2), dm);
    EXPECT_TRUE(!ok);
    EXPECT_TRUE(!pipeline.isRunning());
}

static void test_music_pipeline_mono_input_invalid_device_returns_false() {
    MusicModePipeline pipeline;
    DeviceManager     dm;
    // inputChannels=1 is valid for Music mode but device 998 does not exist.
    const bool ok = pipeline.prepare(makeMusicProfile(1), dm);
    EXPECT_TRUE(!ok);
    EXPECT_TRUE(!pipeline.isRunning());
}

static void test_music_pipeline_wrong_channels_returns_false() {
    MusicModePipeline pipeline;
    DeviceManager     dm;
    AppProfile p = makeMusicProfile(4); // invalid: Music accepts 1 or 2 only
    const bool ok = pipeline.prepare(p, dm);
    EXPECT_TRUE(!ok);
}

static void test_music_pipeline_start_without_prepare_returns_false() {
    MusicModePipeline pipeline;
    EXPECT_TRUE(!pipeline.start());
    EXPECT_TRUE(!pipeline.isRunning());
}

static void test_music_pipeline_status_when_stopped() {
    MusicModePipeline pipeline;
    const PipelineStatus s = pipeline.status();
    EXPECT_TRUE(!s.running);
    EXPECT_TRUE(!s.trackerActive);
    EXPECT_TRUE(!s.brtAvailable);
    EXPECT_TRUE(!s.brtActive);
    EXPECT_TRUE(!s.sofaLoaded);
    EXPECT_TRUE(!s.hrtfUsingFallback);
    EXPECT_TRUE(s.lastError.empty());
    EXPECT_TRUE(s.dropoutCount == 0);
    EXPECT_TRUE(s.lastCallbackMs == 0.0);
    EXPECT_TRUE(s.lastPacketGeneration == 0u);
}

static void test_music_pipeline_status_reports_brt_fields_after_open_attempt() {
    MusicModePipeline pipeline;
    OpenTrackUDP       tracker;
    DeviceManager      dm;
    pipeline.setExternalTracker(&tracker);

    const bool ok = pipeline.prepare(makeMusicStatusProbeProfile(), dm);
    EXPECT_TRUE(!ok);

    const PipelineStatus s = pipeline.status();
    const bool expectedBrtAvailable = BRTContext{}.isAvailable();
    EXPECT_TRUE(s.brtAvailable == expectedBrtAvailable);
    EXPECT_TRUE(!s.brtActive);
    EXPECT_TRUE(!s.sofaLoaded);
    EXPECT_TRUE(!s.hrtfUsingFallback);
    EXPECT_TRUE(s.lastError.empty());
    EXPECT_TRUE(!s.trackerActive);
    EXPECT_TRUE(s.lastPacketGeneration == 0u);
}

static void test_music_pipeline_bypass_toggle_on_stopped_pipeline() {
    MusicModePipeline pipeline;
    // Bypass on a non-running pipeline must not crash.
    pipeline.setBypass(true);
    EXPECT_TRUE(pipeline.isBypassed());
    pipeline.setBypass(false);
    EXPECT_TRUE(!pipeline.isBypassed());
}

int main() {
    // ASIO backend tests
    test_asio_backend_enum_is_distinct_from_wasapi();
    test_asio_profile_has_asio_backend();
    test_game_pipeline_asio_invalid_driver_returns_false();
    test_asio_config_default_driver_name_is_flexasio();
    test_asio_backend_reports_runtime_status_on_open_failure();

    test_game_pipeline_prepare_invalid_device_returns_false();
    test_game_pipeline_start_without_prepare_returns_false();
    test_game_pipeline_status_when_stopped();
    test_game_pipeline_status_reports_brt_fields_after_open_attempt();
    test_game_pipeline_wrong_input_channels_returns_false();

    test_music_pipeline_prepare_invalid_device_returns_false();
    test_music_pipeline_mono_input_invalid_device_returns_false();
    test_music_pipeline_wrong_channels_returns_false();
    test_music_pipeline_start_without_prepare_returns_false();
    test_music_pipeline_status_when_stopped();
    test_music_pipeline_status_reports_brt_fields_after_open_attempt();
    test_music_pipeline_bypass_toggle_on_stopped_pipeline();

    std::fprintf(stdout,
                 "[pipeline_tests] passed=%d failed=%d\n",
                 gTestsPassed, gTestsFailed);
    return gTestsFailed == 0 ? 0 : 1;
}
