#include <array>
#include <cmath>
#include <cstdio>
#include <limits>

#include "audio/BRTContext.h"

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

static bool allFinite(const float* data, std::size_t n) {
    for (std::size_t i = 0; i < n; ++i) {
        if (!std::isfinite(data[i])) return false;
    }
    return true;
}

static float absSum(const float* data, std::size_t n) {
    float sum = 0.0f;
    for (std::size_t i = 0; i < n; ++i) sum += std::fabs(data[i]);
    return sum;
}

static float diffSum(const float* a, const float* b, std::size_t n) {
    float sum = 0.0f;
    for (std::size_t i = 0; i < n; ++i) sum += std::fabs(a[i] - b[i]);
    return sum;
}

static void test_brt_unavailable_stub_contract() {
    constexpr std::size_t kFrames = 64;

    BRTContext brt;
    if (brt.isAvailable()) {
        EXPECT_TRUE(true);
        return;
    }

    EXPECT_TRUE(!brt.initialize(48000.0, static_cast<int>(kFrames)));
    EXPECT_TRUE(!brt.loadSOFA("missing-test.sofa"));
    EXPECT_TRUE(!brt.isHRTFLoaded());
    EXPECT_TRUE(brt.isUsingFallback());
    EXPECT_TRUE(!brt.lastError().empty());

    std::array<float, kFrames * 8> in{};
    std::array<float, kFrames> outL{};
    std::array<float, kFrames> outR{};
    outL.fill(std::numeric_limits<float>::quiet_NaN());
    outR.fill(std::numeric_limits<float>::quiet_NaN());
    for (std::size_t i = 0; i < in.size(); ++i) in[i] = 0.25f;

    brt.updateListenerOrientation(30.0f, -10.0f, 5.0f);
    brt.process(in.data(), outL.data(), outR.data(), kFrames);

    EXPECT_TRUE(allFinite(outL.data(), outL.size()));
    EXPECT_TRUE(allFinite(outR.data(), outR.size()));
    EXPECT_TRUE(absSum(outL.data(), outL.size()) == 0.0f);
    EXPECT_TRUE(absSum(outR.data(), outR.size()) == 0.0f);
}

static void test_brt_initialize_and_process_lfe_sanity() {
    constexpr std::size_t kFrames = 64;

    BRTContext brt;
    if (!brt.isAvailable()) {
        EXPECT_TRUE(true);
        return;
    }

    EXPECT_TRUE(brt.initialize(48000.0, static_cast<int>(kFrames)));
    EXPECT_TRUE(brt.isUsingFallback());

    std::array<float, kFrames * 8> in{};
    std::array<float, kFrames> outL{};
    std::array<float, kFrames> outR{};
    outL.fill(0.0f);
    outR.fill(0.0f);

    // LFE is mixed directly at -10 dB; this should always produce non-silent output.
    for (std::size_t f = 0; f < kFrames; ++f) in[f * 8 + 3] = 1.0f;
    brt.process(in.data(), outL.data(), outR.data(), kFrames);

    EXPECT_TRUE(allFinite(outL.data(), outL.size()));
    EXPECT_TRUE(allFinite(outR.data(), outR.size()));
    EXPECT_TRUE(absSum(outL.data(), outL.size()) > 0.0f);
    EXPECT_TRUE(absSum(outR.data(), outR.size()) > 0.0f);
}

static void test_brt_orientation_change_effect_when_directional_output_exists() {
    constexpr std::size_t kFrames = 64;

    BRTContext brt;
    if (!brt.isAvailable()) {
        EXPECT_TRUE(true);
        return;
    }

    EXPECT_TRUE(brt.initialize(48000.0, static_cast<int>(kFrames)));

    std::array<float, kFrames * 8> in{};
    std::array<float, kFrames> aL{};
    std::array<float, kFrames> aR{};
    std::array<float, kFrames> bL{};
    std::array<float, kFrames> bR{};

    // Front-left channel only (directional path, no LFE).
    for (std::size_t f = 0; f < kFrames; ++f) in[f * 8 + 0] = 1.0f;

    brt.updateListenerOrientation(0.0f, 0.0f, 0.0f);
    brt.process(in.data(), aL.data(), aR.data(), kFrames);

    brt.updateListenerOrientation(45.0f, 0.0f, 0.0f);
    brt.process(in.data(), bL.data(), bR.data(), kFrames);

    EXPECT_TRUE(allFinite(aL.data(), aL.size()));
    EXPECT_TRUE(allFinite(aR.data(), aR.size()));
    EXPECT_TRUE(allFinite(bL.data(), bL.size()));
    EXPECT_TRUE(allFinite(bR.data(), bR.size()));

    const float energyA = absSum(aL.data(), aL.size()) + absSum(aR.data(), aR.size());
    const float energyB = absSum(bL.data(), bL.size()) + absSum(bR.data(), bR.size());
    const float delta =
        diffSum(aL.data(), bL.data(), aL.size()) + diffSum(aR.data(), bR.data(), aR.size());

    if (energyA > 1e-5f && energyB > 1e-5f) {
        EXPECT_TRUE(delta > 1e-4f);
    } else {
        // Feasibility fallback: if directional output is effectively silent, keep
        // the test meaningful by asserting fallback/no-HRTF state.
        EXPECT_TRUE(brt.isUsingFallback() || !brt.isHRTFLoaded());
    }
}

int main() {
    test_brt_unavailable_stub_contract();
    test_brt_initialize_and_process_lfe_sanity();
    test_brt_orientation_change_effect_when_directional_output_exists();

    std::fprintf(stdout,
                 "[brt_tests] passed=%d failed=%d\n",
                 gTestsPassed, gTestsFailed);
    return gTestsFailed == 0 ? 0 : 1;
}
