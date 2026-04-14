#pragma once
#include "audio/Ambisonics.h"
#include "dsp/Convolution.h"
#include "hrtf/HRTFLoader.h"
#include <array>
#include <cstddef>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// Binaural decoder: B-format ambisonics → stereo headphone output.
//
// Decoding strategy (first order):
//   Virtual speakers are decoded at a set of fixed positions (e.g. the eight
//   vertices of a cube).  Each virtual speaker signal is convolved with the
//   corresponding HRTF impulse response.  Left and right ear outputs are
//   summed across all virtual speakers.
//
// No heap allocation inside process().
// ─────────────────────────────────────────────────────────────────────────────
class BinauralRenderer {
public:
    // numVirtualSpeakers must be ≤ kMaxVSpeakers
    explicit BinauralRenderer(std::size_t maxBlockSize  = kMaxBlockSize,
                               std::size_t numVSpeakers  = 8);

    // Attach an HRTF dataset (must be called before process()).
    void setHRTF(const HRTFLoader& loader);

    // Process one block of B-format → stereo output.
    // bformat  – 4×numSamples planar buffer (output from Ambisonics)
    // outLeft  – output left  channel (numSamples)
    // outRight – output right channel (numSamples)
    void process(const float bformat[kAmbiChannels][kMaxBlockSize],
                 std::size_t numSamples,
                 float* outLeft,
                 float* outRight);

private:
    static constexpr std::size_t kMaxVSpeakers = 8;

    struct VirtualSpeaker {
        float azDeg;
        float elDeg;
        // Ambisonics decoding gains [W, X, Y, Z]
        float decGain[kAmbiChannels];
        Convolution convLeft;
        Convolution convRight;
    };

    std::array<VirtualSpeaker, kMaxVSpeakers> speakers_{};
    std::size_t numSpeakers_;
    std::size_t maxBlockSize_;

    // Scratch buffers (pre-allocated, no RT allocation)
    float vsignal_[kMaxVSpeakers][kMaxBlockSize]{};

    void computeDecodingGains();
    void prepareConvolutions(const HRTFLoader& loader);
};

} // namespace sht
