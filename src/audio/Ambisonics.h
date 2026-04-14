#pragma once
#include <array>
#include <cstddef>
#include "util/Orientation.h"

namespace sht {

// Maximum supported block size (pre-allocated).
inline constexpr std::size_t kMaxBlockSize   = 512;
// First-order ambisonics: W, X, Y, Z
inline constexpr std::size_t kAmbiChannels   = 4;
// 7.1 surround input channels
inline constexpr std::size_t kSurroundChannels = 8;

// ─────────────────────────────────────────────────────────────────────────────
// Converts a 7.1 interleaved buffer to first-order B-format ambisonics
// and rotates the sound field according to the listener orientation.
// All internal buffers are pre-allocated.  No heap allocation in process().
// ─────────────────────────────────────────────────────────────────────────────
class Ambisonics {
public:
    explicit Ambisonics(std::size_t maxBlockSize = kMaxBlockSize);

    // Encode 7.1 multi-channel input and rotate by 'orientation' (degrees).
    // input  – interleaved 7.1 samples (numSamples * 8 floats)
    // output – B-format W/X/Y/Z planar (numSamples per channel, 4 channels)
    //          layout: output[ch * numSamples + sample]
    void process(const float* input, std::size_t numSamples,
                 const Orientation& orientation,
                 float output[kAmbiChannels][kMaxBlockSize]);

private:
    // 7.1 speaker positions (azimuth, elevation) in degrees.
    // Azimuth: 0=front, positive=left, negative=right.
    // ch0=FrontLeft, ch1=FrontRight, ch2=Center, ch3=LFE,
    // ch4=RearLeft,  ch5=RearRight,  ch6=SideLeft, ch7=SideRight
    struct SpeakerPos { float az; float el; };
    static constexpr std::array<SpeakerPos, kSurroundChannels> kSpeakers = {{
        {  30.0f, 0.0f },  // Front Left
        { -30.0f, 0.0f },  // Front Right
        {   0.0f, 0.0f },  // Center
        {   0.0f, 0.0f },  // LFE  (encoded at center)
        { 110.0f, 0.0f },  // Rear Left
        {-110.0f, 0.0f },  // Rear Right
        {  90.0f, 0.0f },  // Side Left
        { -90.0f, 0.0f },  // Side Right
    }};

    // Pre-computed B-format encoding gains [speaker][ambi_ch]
    // Layout: gains_[speaker][W, X, Y, Z]
    float encGains_[kSurroundChannels][kAmbiChannels]{};

    void computeEncodingGains();
};

} // namespace sht
