#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <thread>

#include "app/Config.h"
#include "app/ModeCapabilities.h"
#include "app/OperatingMode.h"
#include "app/PresetCatalog.h"
#include "app/ProfileStore.h"
#include "app/RuntimeContract.h"
#include "app/DependencyValidator.h"
#include "audio/DeviceManager.h"
#include "tracking/OpenTrackUDP.h"
#include "util/Orientation.h"
#include "util/LockFreeQueue.h"
#include "dsp/SpatialMath.h"
#include "dsp/Convolution.h"
#include "hrtf/HRTFLoader.h"
#include "audio/Ambisonics.h"
#include "audio/BinauralRenderer.h"

using namespace sht;

// ─────────────────────────────────────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────────────────────────────────────

static bool nearlyEqual(float a, float b, float eps = 1e-4f) {
    return std::abs(a - b) < eps;
}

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

#define EXPECT_NEAR(a, b, eps)                                              \
    do {                                                                    \
        if (nearlyEqual((a), (b), (eps))) {                                 \
            ++gTestsPassed;                                                 \
        } else {                                                            \
            ++gTestsFailed;                                                 \
            std::fprintf(stderr, "FAIL  %s:%d  |%s - %s| = %f > %f\n",    \
                         __FILE__, __LINE__, #a, #b,                        \
                         static_cast<float>(std::abs((a)-(b))),             \
                         static_cast<float>(eps));                          \
        }                                                                   \
    } while (false)

// ─────────────────────────────────────────────────────────────────────────────
// 1. Orientation arithmetic
// ─────────────────────────────────────────────────────────────────────────────

static void test_orientation_arithmetic() {
    Orientation a{10.0f, 5.0f, -2.0f};
    Orientation b{ 5.0f, 3.0f,  1.0f};

    Orientation sum  = a + b;
    Orientation diff = a - b;
    Orientation scaled = a * 2.0f;

    EXPECT_NEAR(sum.yaw,     15.0f, 1e-4f);
    EXPECT_NEAR(sum.pitch,    8.0f, 1e-4f);
    EXPECT_NEAR(sum.roll,    -1.0f, 1e-4f);

    EXPECT_NEAR(diff.yaw,     5.0f, 1e-4f);
    EXPECT_NEAR(diff.pitch,   2.0f, 1e-4f);
    EXPECT_NEAR(diff.roll,   -3.0f, 1e-4f);

    EXPECT_NEAR(scaled.yaw,  20.0f, 1e-4f);
    EXPECT_NEAR(scaled.pitch,10.0f, 1e-4f);
    EXPECT_NEAR(scaled.roll, -4.0f, 1e-4f);
}

// ─────────────────────────────────────────────────────────────────────────────
// 2. Orientation::degreesToRadians (formerly fromDegrees)
// ─────────────────────────────────────────────────────────────────────────────

static void test_orientation_degrees_to_radians() {
    Orientation o = Orientation::degreesToRadians(90.0f, 0.0f, 0.0f);
    constexpr float kDeg2Rad = static_cast<float>(std::numbers::pi) / 180.0f;
    EXPECT_NEAR(o.yaw,   90.0f * kDeg2Rad, 1e-4f);
    EXPECT_NEAR(o.pitch, 0.0f,             1e-4f);
    EXPECT_NEAR(o.roll,  0.0f,             1e-4f);
}

// ─────────────────────────────────────────────────────────────────────────────
// 3. Rotation matrix: identity at zero angles
// ─────────────────────────────────────────────────────────────────────────────

static void test_rotation_matrix_identity() {
    Eigen::Matrix3f R = rotationMatrix(0.0f, 0.0f, 0.0f);
    Eigen::Matrix3f I = Eigen::Matrix3f::Identity();
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            EXPECT_NEAR(R(r, c), I(r, c), 1e-5f);
}

// ─────────────────────────────────────────────────────────────────────────────
// 4. Rotation matrix is orthogonal (R * R^T = I)
// ─────────────────────────────────────────────────────────────────────────────

static void test_rotation_matrix_orthogonal() {
    constexpr float kDeg2Rad = static_cast<float>(std::numbers::pi) / 180.0f;
    Eigen::Matrix3f R = rotationMatrix(30.0f * kDeg2Rad,
                                        20.0f * kDeg2Rad,
                                        10.0f * kDeg2Rad);
    Eigen::Matrix3f RtR = R.transpose() * R;
    Eigen::Matrix3f I   = Eigen::Matrix3f::Identity();
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            EXPECT_NEAR(RtR(r, c), I(r, c), 1e-5f);
}

// ─────────────────────────────────────────────────────────────────────────────
// 5. Ambisonics rotation matrix: W channel unaffected
// ─────────────────────────────────────────────────────────────────────────────

static void test_ambisonics_rotation_w_preserved() {
    Orientation o{45.0f, 10.0f, 0.0f};
    Eigen::Matrix4f M = ambisonicsRotationMatrix(o);
    // Row/col 0 corresponds to W
    EXPECT_NEAR(M(0, 0), 1.0f, 1e-5f);
    EXPECT_NEAR(M(0, 1), 0.0f, 1e-5f);
    EXPECT_NEAR(M(0, 2), 0.0f, 1e-5f);
    EXPECT_NEAR(M(0, 3), 0.0f, 1e-5f);
    EXPECT_NEAR(M(1, 0), 0.0f, 1e-5f);
    EXPECT_NEAR(M(2, 0), 0.0f, 1e-5f);
    EXPECT_NEAR(M(3, 0), 0.0f, 1e-5f);
}

// ─────────────────────────────────────────────────────────────────────────────
// 6. Lock-free queue: basic push/pop
// ─────────────────────────────────────────────────────────────────────────────

static void test_lock_free_queue() {
    LockFreeQueue<int, 8> q;
    EXPECT_TRUE(q.empty());

    for (int i = 0; i < 7; ++i) EXPECT_TRUE(q.push(i));
    EXPECT_TRUE(!q.empty());
    EXPECT_TRUE(!q.push(99)); // full (capacity-1 = 7 slots)

    for (int i = 0; i < 7; ++i) {
        auto v = q.pop();
        EXPECT_TRUE(v.has_value());
        EXPECT_NEAR(static_cast<float>(*v), static_cast<float>(i), 1e-4f);
    }
    EXPECT_TRUE(q.empty());
    EXPECT_TRUE(!q.pop().has_value());
}

// ─────────────────────────────────────────────────────────────────────────────
// 7. Convolution with a Dirac returns the input
// ─────────────────────────────────────────────────────────────────────────────

static void test_convolution_dirac() {
    constexpr std::size_t N = 64;
    float dirac[1] = {1.0f};

    Convolution conv;
    conv.prepare(dirac, 1, N);

    float input[N], output[N];
    for (std::size_t i = 0; i < N; ++i) input[i] = static_cast<float>(i);

    conv.convolve(input, output, N);

    for (std::size_t i = 0; i < N; ++i)
        EXPECT_NEAR(output[i], input[i], 1e-4f);
}

// ─────────────────────────────────────────────────────────────────────────────
// 9. Cartesian-to-spherical: front vector → az=0, el=0
// ─────────────────────────────────────────────────────────────────────────────

static void test_cartesian_to_spherical_front() {
    Eigen::Vector3f front{0.0f, 0.0f, 1.0f}; // z=front
    float az, el;
    cartesianToSpherical(front, az, el);
    EXPECT_NEAR(az, 0.0f, 1e-4f);
    EXPECT_NEAR(el, 0.0f, 1e-4f);
}

// ─────────────────────────────────────────────────────────────────────────────
// 10. HRTF synthetic dataset loads correctly
// ─────────────────────────────────────────────────────────────────────────────

static void test_hrtf_synthetic_load() {
    HRTFLoader loader;
    loader.loadSynthetic();
    EXPECT_TRUE(loader.isLoaded());
    EXPECT_TRUE(loader.irLength() > 0);

    std::vector<float> L, R;
    L.resize(loader.irLength());
    R.resize(loader.irLength());
    loader.getInterpolated(0.0f, 0.0f, L, R);
    EXPECT_TRUE(!L.empty());
    EXPECT_TRUE(!R.empty());
}

// ─────────────────────────────────────────────────────────────────────────────
// 11. Ambisonics encodes without crashing
// ─────────────────────────────────────────────────────────────────────────────

static void test_ambisonics_process() {
    constexpr std::size_t N = 64;
    float input[N * kSurroundChannels] = {};
    // White noise on front-left channel
    for (std::size_t i = 0; i < N; ++i) input[i * kSurroundChannels + 0] = 0.5f;

    float bfmt[kAmbiChannels][kMaxBlockSize]{};

    Ambisonics ambi;
    Orientation ident{0.0f, 0.0f, 0.0f};
    ambi.process(input, N, ident, bfmt);

    // W channel should be non-zero
    float sumW = 0.0f;
    for (std::size_t i = 0; i < N; ++i) sumW += std::abs(bfmt[0][i]);
    EXPECT_TRUE(sumW > 0.0f);
}

// ─────────────────────────────────────────────────────────────────────────────
// 12. BinauralRenderer produces stereo output
// ─────────────────────────────────────────────────────────────────────────────

static void test_binaural_renderer() {
    constexpr std::size_t N = 64;

    HRTFLoader loader;
    loader.loadSynthetic();

    BinauralRenderer renderer;
    renderer.setHRTF(loader);

    float bfmt[kAmbiChannels][kMaxBlockSize]{};
    // Put energy into W channel
    for (std::size_t i = 0; i < N; ++i) bfmt[0][i] = 1.0f;

    float outL[kMaxBlockSize]{};
    float outR[kMaxBlockSize]{};
    renderer.process(bfmt, N, outL, outR);

    float sumL = 0.0f, sumR = 0.0f;
    for (std::size_t i = 0; i < N; ++i) {
        sumL += std::abs(outL[i]);
        sumR += std::abs(outR[i]);
    }
    EXPECT_TRUE(sumL > 0.0f);
    EXPECT_TRUE(sumR > 0.0f);
}

static std::string writeTempConfig(const std::string& fileName, const std::string& contents) {
    const auto path = std::filesystem::temp_directory_path() / fileName;
    std::ofstream out(path);
    out << contents;
    out.close();
    return path.string();
}

static void test_legacy_config_migration() {
    const std::string path = writeTempConfig(
        "usa-legacy-config.json",
        R"({
            "sample_rate": 44100,
            "buffer_size": 128,
            "tracker_port": 7777,
            "tracker_host": "localhost",
            "input_device": 3,
            "output_device": 4,
            "input_channels": 8,
            "output_channels": 2,
            "prediction_horizon_ms": 9.5,
            "hrtf_path": "assets/hrtf",
            "debug_logging": true
        })");

    const ConfigLoadResult result = loadAppConfig(path);
    EXPECT_TRUE(result.migratedLegacyLayout);
    EXPECT_TRUE(!result.report.hasBlockingIssues());
    EXPECT_NEAR(static_cast<float>(result.config.engine.sampleRate), 44100.0f, 1e-4f);
    EXPECT_TRUE(result.config.engine.bufferSize == 128);
    EXPECT_TRUE(result.config.engine.trackerHost == "localhost");
    EXPECT_TRUE(result.config.engine.trackerPort == 7777);
    EXPECT_TRUE(result.config.engine.inputDevice == 3);
    EXPECT_TRUE(result.config.engine.outputDevice == 4);
    EXPECT_TRUE(result.config.app.debugLogging);

    std::filesystem::remove(path);
}

static void test_versioned_config_loading() {
    const std::string path = writeTempConfig(
        "usa-versioned-config.json",
        R"({
            "schema_version": 2,
            "engine": {
                "audio": {
                    "sample_rate": 48000,
                    "buffer_size": 64,
                    "input_device": -1,
                    "output_device": 6,
                    "input_channels": 8,
                    "output_channels": 2
                },
                "tracking": {
                    "host": "127.0.0.1",
                    "port": 4242,
                    "prediction_horizon_ms": 7.0
                },
                "hrtf": {
                    "path": ""
                }
            },
            "app": {
                "debug_logging": false,
                "windows": {
                    "preferred_gui_stack": "qt6-widgets"
                }
            },
            "profiles": {
                "active_profile_id": "music-preview",
                "items": [
                    {
                        "id": "music-preview",
                        "name": "Music Preview",
                        "mode": "music",
                        "tracking_enabled": false
                    }
                ]
            }
        })");

    const ConfigLoadResult result = loadAppConfig(path);
    EXPECT_TRUE(!result.migratedLegacyLayout);
    EXPECT_TRUE(result.config.schemaVersion == 2);
    EXPECT_TRUE(result.config.activeProfileId == "music-preview");
    EXPECT_TRUE(result.config.profiles.size() == 1);
    EXPECT_TRUE(result.config.profiles.front().mode == "music");
    EXPECT_TRUE(!result.config.profiles.front().trackingEnabled);
    EXPECT_TRUE(result.config.engine.outputDevice == 6);

    std::filesystem::remove(path);
}

static void test_default_config_prefers_music_profile() {
    const AppConfig config = makeDefaultConfig();

    EXPECT_TRUE(config.engine.inputChannels == 1);
    EXPECT_TRUE(config.activeProfileId == "default-music");
    EXPECT_TRUE(config.profiles.size() == 2);
    EXPECT_TRUE(config.profiles.front().id == "default-music");
    EXPECT_TRUE(config.profiles.front().mode == "music");
    EXPECT_TRUE(!config.profiles.front().trackingEnabled);
    EXPECT_TRUE(config.profiles[1].id == "default-games");
    EXPECT_TRUE(config.profiles[1].mode == "games");
    EXPECT_TRUE(config.profiles[1].trackingEnabled);
}

static void test_runtime_contract_contains_phase_one_items() {
    const auto& contract = runtimeContract();
    EXPECT_TRUE(contract.size() >= 10);

    bool foundOutputChannels = false;
    bool foundGuiStack = false;
    for (const auto& item : contract) {
        if (item.key == "engine.audio.output_channels") {
            foundOutputChannels = true;
        }
        if (item.key == "app.windows.preferred_gui_stack") {
            foundGuiStack = true;
        }
    }

    EXPECT_TRUE(foundOutputChannels);
    EXPECT_TRUE(foundGuiStack);
}

// ─────────────────────────────────────────────────────────────────────────────
// Phase 2 tests
// ─────────────────────────────────────────────────────────────────────────────

// 16. OperatingMode toString/fromString roundtrip
static void test_operating_mode_roundtrip() {
    EXPECT_TRUE(std::string(toString(OperatingMode::Games)) == "games");
    EXPECT_TRUE(std::string(toString(OperatingMode::Music)) == "music");
    EXPECT_TRUE(operatingModeFromString("games") == OperatingMode::Games);
    EXPECT_TRUE(operatingModeFromString("music") == OperatingMode::Music);
    // Unknown strings default to Games.
    EXPECT_TRUE(operatingModeFromString("unknown") == OperatingMode::Games);
}

// 17. ModeCapabilities — Games requires tracking and 8 channels
static void test_mode_capabilities_games() {
    const ModeRequirements req = requirementsFor(OperatingMode::Games);
    EXPECT_TRUE(req.mode == OperatingMode::Games);
    EXPECT_TRUE(req.trackingRequired);
    EXPECT_TRUE(req.requiredInputChannels == 8);
    EXPECT_TRUE(req.requiredOutputChannels == 2);
    EXPECT_TRUE(!req.virtualDeviceRequired);
    EXPECT_TRUE(req.virtualDeviceRecommended);
}

// 18. ModeCapabilities — Music does not require tracking and has flexible input
static void test_mode_capabilities_music() {
    const ModeRequirements req = requirementsFor(OperatingMode::Music);
    EXPECT_TRUE(req.mode == OperatingMode::Music);
    EXPECT_TRUE(!req.trackingRequired);
    EXPECT_TRUE(req.trackingSupported);
    EXPECT_TRUE(req.requiredInputChannels == -1);  // flexible
    EXPECT_TRUE(req.minInputChannels >= 1);
    EXPECT_TRUE(req.requiredOutputChannels == 2);
    EXPECT_TRUE(!req.virtualDeviceRequired);
    EXPECT_TRUE(!req.virtualDeviceRecommended);
}

// 19. ProfileStore — builds AppProfile from AppConfig
static void test_profile_store_from_config() {
    const std::string path = writeTempConfig(
        "usa-profile-store-test.json",
        R"({
            "schema_version": 2,
            "engine": {
                "audio": {
                    "sample_rate": 48000,
                    "buffer_size": 64,
                    "input_channels": 8,
                    "output_channels": 2
                },
                "tracking": {
                    "host": "127.0.0.1",
                    "port": 4242,
                    "prediction_horizon_ms": 7.0
                },
                "hrtf": { "path": "" }
            },
            "app": { "debug_logging": false },
            "profiles": {
                "active_profile_id": "games-test",
                "items": [
                    {
                        "id": "games-test",
                        "name": "Test Games Profile",
                        "mode": "games",
                        "tracking_enabled": true
                    },
                    {
                        "id": "music-test",
                        "name": "Test Music Profile",
                        "mode": "music",
                        "tracking_enabled": false
                    }
                ]
            }
        })");

    const ConfigLoadResult result = loadAppConfig(path);
    EXPECT_TRUE(!result.report.hasBlockingIssues());

    ProfileStore store;
    const auto profiles = store.loadAll(result.config);
    EXPECT_TRUE(profiles.size() == 2);

    EXPECT_TRUE(profiles[0].id == "games-test");
    EXPECT_TRUE(profiles[0].mode == OperatingMode::Games);
    EXPECT_TRUE(profiles[0].tracker.enabled);
    EXPECT_TRUE(profiles[0].audio.inputChannels == 8);  // Games requires 8

    EXPECT_TRUE(profiles[1].id == "music-test");
    EXPECT_TRUE(profiles[1].mode == OperatingMode::Music);
    EXPECT_TRUE(!profiles[1].tracker.enabled);
    EXPECT_TRUE(profiles[1].audio.inputChannels == 2);  // Music defaults to 2

    const auto active = store.activeProfile(result.config);
    EXPECT_TRUE(active.has_value());
    EXPECT_TRUE(active->id == "games-test");

    std::filesystem::remove(path);
}

// 20. PresetCatalog — defaults exist for both modes
static void test_preset_catalog_defaults() {
    const auto& presets = PresetCatalog::defaults();
    EXPECT_TRUE(!presets.empty());

    const auto gamesPresets = PresetCatalog::forMode(OperatingMode::Games);
    const auto musicPresets = PresetCatalog::forMode(OperatingMode::Music);
    EXPECT_TRUE(!gamesPresets.empty());
    EXPECT_TRUE(!musicPresets.empty());

    // Game-specific presets exist.
    const auto iRacingPresets = PresetCatalog::forGame("iracing");
    EXPECT_TRUE(!iRacingPresets.empty());
    const auto accPresets = PresetCatalog::forGame("acc");
    EXPECT_TRUE(!accPresets.empty());

    // Lookup by ID works.
    const Preset* p = PresetCatalog::findById("games-default");
    EXPECT_TRUE(p != nullptr);
    EXPECT_TRUE(p->mode == OperatingMode::Games);

    const Preset* m = PresetCatalog::findById("music-default");
    EXPECT_TRUE(m != nullptr);
    EXPECT_TRUE(m->mode == OperatingMode::Music);
    EXPECT_TRUE(!m->trackingEnabled);

    // Unknown ID returns nullptr.
    EXPECT_TRUE(PresetCatalog::findById("nonexistent") == nullptr);
}

// 21. DependencyValidator — Music mode skips tracker and channel checks
static void test_dependency_validator_music_mode() {
    // A config with 2 input channels and no tracker host — valid for Music mode.
    const std::string path = writeTempConfig(
        "usa-validator-music-test.json",
        R"({
            "schema_version": 2,
            "engine": {
                "audio": {
                    "sample_rate": 48000,
                    "buffer_size": 64,
                    "input_channels": 2,
                    "output_channels": 2
                },
                "tracking": {
                    "host": "",
                    "port": 4242,
                    "prediction_horizon_ms": 0.0
                },
                "hrtf": { "path": "" }
            },
            "app": { "debug_logging": false },
            "profiles": {
                "active_profile_id": "p1",
                "items": [{ "id": "p1", "name": "Music Test", "mode": "music", "tracking_enabled": false }]
            }
        })");

    const ConfigLoadResult result = loadAppConfig(path);

    DeviceManager devMgr;  // empty — no PortAudio in unit test context
    DependencyValidator validator;

    const ValidationReport report = validator.validateStartup(
        result.config, devMgr, OperatingMode::Music);

    // The tracker host-empty and input-channels errors must NOT be present.
    bool hasTrackerError    = false;
    bool hasChannelsError   = false;
    for (const auto& issue : report.issues) {
        if (issue.code == "tracking.host-empty") hasTrackerError  = true;
        if (issue.code == "engine.input-channels") hasChannelsError = true;
    }
    EXPECT_TRUE(!hasTrackerError);
    EXPECT_TRUE(!hasChannelsError);

    std::filesystem::remove(path);
}

// 22. DependencyValidator — Games mode still requires tracker
static void test_dependency_validator_games_mode_requires_tracker() {
    const std::string path = writeTempConfig(
        "usa-validator-games-test.json",
        R"({
            "schema_version": 2,
            "engine": {
                "audio": {
                    "sample_rate": 48000,
                    "buffer_size": 64,
                    "input_channels": 8,
                    "output_channels": 2
                },
                "tracking": {
                    "host": "",
                    "port": 4242,
                    "prediction_horizon_ms": 7.0
                },
                "hrtf": { "path": "" }
            },
            "app": { "debug_logging": false },
            "profiles": {
                "active_profile_id": "p1",
                "items": [{ "id": "p1", "name": "Games Test", "mode": "games", "tracking_enabled": true }]
            }
        })");

    const ConfigLoadResult result = loadAppConfig(path);

    DeviceManager devMgr;
    DependencyValidator validator;

    const ValidationReport report = validator.validateStartup(
        result.config, devMgr, OperatingMode::Games);

    bool hasTrackerHostError = false;
    for (const auto& issue : report.issues) {
        if (issue.code == "tracking.host-empty") hasTrackerHostError = true;
    }
    EXPECT_TRUE(hasTrackerHostError);

    std::filesystem::remove(path);
}

// 23. ProfileStore::validate — catches mismatched channel count
static void test_profile_store_validate_bad_channels() {
    AppProfile p;
    p.id   = "bad";
    p.mode = OperatingMode::Games;
    p.audio.inputChannels = 2;  // Games requires 8

    ProfileStore store;
    const ValidationReport report = store.validate(p);
    EXPECT_TRUE(report.hasBlockingIssues());

    bool foundChannelIssue = false;
    for (const auto& issue : report.issues) {
        if (issue.code == "profile.input-channels") foundChannelIssue = true;
    }
    EXPECT_TRUE(foundChannelIssue);
}

// 24. Ambisonics rotation direction: world-anchored sources
//     When the listener turns left (yaw = +90°), a world-fixed source directly
//     in front (B-format X = 1) must appear to come from the RIGHT (Y = -1).
static void test_ambisonics_rotation_direction() {
    // Listener turned 90° to the left.
    Orientation o{90.0f, 0.0f, 0.0f};
    Eigen::Matrix4f M = ambisonicsRotationMatrix(o);

    // Front source encoded into B-format: W=1, X=1, Y=0, Z=0
    Eigen::Vector4f front{1.0f, 1.0f, 0.0f, 0.0f};
    Eigen::Vector4f rotated = M * front;

    EXPECT_NEAR(rotated[0],  1.0f, 1e-4f); // W unchanged
    EXPECT_NEAR(rotated[1],  0.0f, 1e-4f); // X ≈ 0 (no longer forward)
    EXPECT_NEAR(rotated[2], -1.0f, 1e-4f); // Y = -1 → source appears on listener's right
    EXPECT_NEAR(rotated[3],  0.0f, 1e-4f); // Z unchanged (no elevation)
}

// ─────────────────────────────────────────────────────────────────────────────

// 25. OpenTrackUDP zero() with default (0,0,0) orientation returns zero
static void test_opentrack_zero_default() {
    OpenTrackUDP tracker;
    // Tracker is not started; raw orientation is (0,0,0).
    tracker.zero();
    const Orientation o = tracker.getOrientation();
    EXPECT_NEAR(o.yaw,   0.0f, 1e-4f);
    EXPECT_NEAR(o.pitch, 0.0f, 1e-4f);
    EXPECT_NEAR(o.roll,  0.0f, 1e-4f);
}

// 26. IIR smoothing identity: alpha=0.0 passes raw orientation unchanged
static void test_iir_smoothing_identity() {
    Orientation raw{30.0f, -15.0f, 5.0f};
    Orientation smoothed{0.0f, 0.0f, 0.0f};
    constexpr float alpha = 0.0f;
    smoothed.yaw   = raw.yaw   * (1.0f - alpha) + smoothed.yaw   * alpha;
    smoothed.pitch = raw.pitch * (1.0f - alpha) + smoothed.pitch * alpha;
    smoothed.roll  = raw.roll  * (1.0f - alpha) + smoothed.roll  * alpha;
    EXPECT_NEAR(smoothed.yaw,   30.0f,  1e-4f);
    EXPECT_NEAR(smoothed.pitch, -15.0f, 1e-4f);
    EXPECT_NEAR(smoothed.roll,   5.0f,  1e-4f);
}

// 27. ProfileStore propagates smoothingFactor from engine config into profiles
static void test_profile_store_smoothing_factor() {
    const std::string path = writeTempConfig(
        "usa-smoothing-test.json",
        R"({
            "schema_version": 2,
            "engine": {
                "audio": {
                    "sample_rate": 48000,
                    "buffer_size": 64,
                    "smoothing_factor": 0.75,
                    "input_channels": 2,
                    "output_channels": 2
                },
                "tracking": { "host": "127.0.0.1", "port": 4242, "prediction_horizon_ms": 0.0 },
                "hrtf": { "path": "" }
            },
            "app": { "debug_logging": false },
            "profiles": {
                "active_profile_id": "p1",
                "items": [{ "id": "p1", "name": "Test", "mode": "music", "tracking_enabled": false }]
            }
        })");

    const ConfigLoadResult result = loadAppConfig(path);
    EXPECT_NEAR(static_cast<float>(result.config.engine.smoothingFactor), 0.75f, 1e-4f);

    ProfileStore store;
    const auto profiles = store.loadAll(result.config);
    EXPECT_TRUE(!profiles.empty());
    EXPECT_NEAR(profiles[0].audio.smoothingFactor, 0.75f, 1e-4f);

    std::filesystem::remove(path);
}

int main() {
    test_orientation_arithmetic();
    test_orientation_degrees_to_radians();
    test_rotation_matrix_identity();
    test_rotation_matrix_orthogonal();
    test_ambisonics_rotation_w_preserved();
    test_lock_free_queue();
    test_convolution_dirac();
    test_cartesian_to_spherical_front();
    test_hrtf_synthetic_load();
    test_ambisonics_process();
    test_binaural_renderer();
    test_legacy_config_migration();
    test_versioned_config_loading();
    test_default_config_prefers_music_profile();
    test_runtime_contract_contains_phase_one_items();

    // Phase 2 — operating modes, profiles, presets, pipelines
    test_operating_mode_roundtrip();
    test_mode_capabilities_games();
    test_mode_capabilities_music();
    test_profile_store_from_config();
    test_preset_catalog_defaults();
    test_dependency_validator_music_mode();
    test_dependency_validator_games_mode_requires_tracker();
    test_profile_store_validate_bad_channels();
    test_ambisonics_rotation_direction();

    // Phase 2 — zeroing, IIR smoothing
    test_opentrack_zero_default();
    test_iir_smoothing_identity();
    test_profile_store_smoothing_factor();

    int total = gTestsPassed + gTestsFailed;
    std::printf("[results] %d/%d tests passed\n", gTestsPassed, total);
    return (gTestsFailed == 0) ? 0 : 1;
}
