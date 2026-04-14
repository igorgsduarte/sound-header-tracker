#include "audio/BinauralRenderer.h"
#include <cmath>
#include <cstring>
#include <numbers>

namespace usa {

// ─────────────────────────────────────────────────────────────────────────────
// Virtual speaker layout (8-point cube)
// ─────────────────────────────────────────────────────────────────────────────
static constexpr std::array<std::pair<float,float>, 8> kVSpeakerLayout = {{
    {  45.0f,  35.26f },  // front-left-up
    { -45.0f,  35.26f },  // front-right-up
    { 135.0f,  35.26f },  // rear-left-up
    {-135.0f,  35.26f },  // rear-right-up
    {  45.0f, -35.26f },  // front-left-down
    { -45.0f, -35.26f },  // front-right-down
    { 135.0f, -35.26f },  // rear-left-down
    {-135.0f, -35.26f },  // rear-right-down
}};

BinauralRenderer::BinauralRenderer(std::size_t maxBlockSize,
                                    std::size_t numVSpeakers)
    : numSpeakers_(numVSpeakers > kMaxVSpeakers ? kMaxVSpeakers : numVSpeakers)
    , maxBlockSize_(maxBlockSize) {

    for (std::size_t i = 0; i < numSpeakers_; ++i) {
        speakers_[i].azDeg = kVSpeakerLayout[i].first;
        speakers_[i].elDeg = kVSpeakerLayout[i].second;
    }
    computeDecodingGains();
}

void BinauralRenderer::computeDecodingGains() {
    constexpr float kDeg2Rad = static_cast<float>(std::numbers::pi) / 180.0f;
    // Maximum-rE decoder gains for first-order ambisonics
    // W gain = 1/sqrt(2), X/Y/Z = cos(el)*cos/sin(az), sin(el)
    constexpr float kW = 1.0f / std::numbers::sqrt2_v<float>;
    for (std::size_t i = 0; i < numSpeakers_; ++i) {
        float az = speakers_[i].azDeg * kDeg2Rad;
        float el = speakers_[i].elDeg * kDeg2Rad;
        speakers_[i].decGain[0] = kW;
        speakers_[i].decGain[1] = std::cos(el) * std::cos(az);
        speakers_[i].decGain[2] = std::cos(el) * std::sin(az);
        speakers_[i].decGain[3] = std::sin(el);
    }
}

void BinauralRenderer::setHRTF(const HRTFLoader& loader) {
    prepareConvolutions(loader);
}

void BinauralRenderer::prepareConvolutions(const HRTFLoader& loader) {
    std::vector<float> leftIR, rightIR;

    for (std::size_t i = 0; i < numSpeakers_; ++i) {
        leftIR.resize(loader.irLength());
        rightIR.resize(loader.irLength());
        loader.getInterpolated(speakers_[i].azDeg, speakers_[i].elDeg,
                               leftIR, rightIR);
        speakers_[i].convLeft .prepare(leftIR .data(), leftIR .size(), maxBlockSize_);
        speakers_[i].convRight.prepare(rightIR.data(), rightIR.size(), maxBlockSize_);
    }
}

void BinauralRenderer::process(const float bformat[kAmbiChannels][kMaxBlockSize],
                                 std::size_t numSamples,
                                 float* outLeft,
                                 float* outRight) {
    std::memset(outLeft,  0, numSamples * sizeof(float));
    std::memset(outRight, 0, numSamples * sizeof(float));

    // Decode B-format to each virtual speaker
    for (std::size_t sp = 0; sp < numSpeakers_; ++sp) {
        float* sig = vsignal_[sp];
        std::memset(sig, 0, numSamples * sizeof(float));

        for (std::size_t c = 0; c < kAmbiChannels; ++c) {
            float g = speakers_[sp].decGain[c];
            for (std::size_t n = 0; n < numSamples; ++n) {
                sig[n] += g * bformat[c][n];
            }
        }

        // HRTF convolution for this virtual speaker
        float convL[kMaxBlockSize];
        float convR[kMaxBlockSize];
        speakers_[sp].convLeft .convolve(sig, convL, numSamples);
        speakers_[sp].convRight.convolve(sig, convR, numSamples);

        // Accumulate into output
        for (std::size_t n = 0; n < numSamples; ++n) {
            outLeft[n]  += convL[n];
            outRight[n] += convR[n];
        }
    }

    // Normalise by number of virtual speakers
    float norm = (numSpeakers_ > 0) ? 1.0f / static_cast<float>(numSpeakers_) : 1.0f;
    for (std::size_t n = 0; n < numSamples; ++n) {
        outLeft[n]  *= norm;
        outRight[n] *= norm;
    }
}

} // namespace usa
