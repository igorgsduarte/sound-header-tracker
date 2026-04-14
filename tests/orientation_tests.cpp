#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <thread>

#include "app/Config.h"
#include "app/RuntimeContract.h"
#include "util/Orientation.h"
#include "util/LockFreeQueue.h"
#include "dsp/SpatialMath.h"
#include "tracking/MotionPredictor.h"
#include "dsp/Convolution.h"
#include "hrtf/HRTFLoader.h"
#include "audio/Ambisonics.h"
#include "audio/BinauralRenderer.h"

using namespace usa;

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
// 2. Orientation::fromDegrees
// ─────────────────────────────────────────────────────────────────────────────

static void test_orientation_from_degrees() {
    Orientation o = Orientation::fromDegrees(90.0f, 0.0f, 0.0f);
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
// 7. Motion predictor: prediction is between current and extrapolated
// ─────────────────────────────────────────────────────────────────────────────

static void test_motion_predictor() {
    MotionPredictor pred(10.0); // 10 ms horizon

    // First call: no velocity yet, returns measured
    Orientation o1{0.0f, 0.0f, 0.0f};
    Orientation p1 = pred.update(o1);
    EXPECT_NEAR(p1.yaw,   0.0f, 1e-3f);

    // Wait a bit and feed a new orientation to establish velocity
    std::this_thread::sleep_for(std::chrono::milliseconds(20));

    Orientation o2{10.0f, 0.0f, 0.0f}; // moved 10 degrees
    Orientation p2 = pred.update(o2);

    // Predicted yaw should be > o2.yaw (extrapolated forward)
    EXPECT_TRUE(p2.yaw >= o2.yaw);
}

// ─────────────────────────────────────────────────────────────────────────────
// 8. Convolution with a Dirac returns the input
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

int main() {
    test_orientation_arithmetic();
    test_orientation_from_degrees();
    test_rotation_matrix_identity();
    test_rotation_matrix_orthogonal();
    test_ambisonics_rotation_w_preserved();
    test_lock_free_queue();
    test_motion_predictor();
    test_convolution_dirac();
    test_cartesian_to_spherical_front();
    test_hrtf_synthetic_load();
    test_ambisonics_process();
    test_binaural_renderer();
    test_legacy_config_migration();
    test_versioned_config_loading();
    test_runtime_contract_contains_phase_one_items();

    int total = gTestsPassed + gTestsFailed;
    std::printf("[results] %d/%d tests passed\n", gTestsPassed, total);
    return (gTestsFailed == 0) ? 0 : 1;
}
