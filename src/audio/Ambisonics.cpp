#include "audio/Ambisonics.h"
#include "dsp/SpatialMath.h"
#include <Eigen/Dense>
#include <cmath>
#include <cstring>
#include <numbers>

namespace sht {

// Speaker positions are defined in Ambisonics.h (kSpeakers).
// Azimuth convention: 0=front, +90=left, -90=right.
// iRacing 7.1 layout (Windows default):
//  ch0=FrontLeft, ch1=FrontRight, ch2=Center, ch3=LFE,
//  ch4=RearLeft,  ch5=RearRight,  ch6=SideLeft, ch7=SideRight

Ambisonics::Ambisonics(std::size_t /*maxBlockSize*/) {
    computeEncodingGains();
}

void Ambisonics::computeEncodingGains() {
    constexpr float kDeg2Rad = std::numbers::pi_v<float> / 180.0f;
    // First-order ambisonics encoding (N3D normalisation):
    //   W = 1/sqrt(2)
    //   X = cos(el)*cos(az)
    //   Y = cos(el)*sin(az)
    //   Z = sin(el)
    constexpr float kW = 1.0f / std::numbers::sqrt2_v<float>;
    for (std::size_t s = 0; s < kSurroundChannels; ++s) {
        float az = kSpeakers[s].az * kDeg2Rad;
        float el = kSpeakers[s].el * kDeg2Rad;
        encGains_[s][0] = kW;                          // W
        encGains_[s][1] = std::cos(el) * std::cos(az); // X (forward)
        encGains_[s][2] = std::cos(el) * std::sin(az); // Y (left)
        encGains_[s][3] = std::sin(el);                // Z (up)
    }
}

void Ambisonics::process(const float* input, std::size_t numSamples,
                          const Orientation& orientation,
                          float output[kAmbiChannels][kMaxBlockSize]) {
    // Zero output
    for (std::size_t c = 0; c < kAmbiChannels; ++c)
        std::memset(output[c], 0, numSamples * sizeof(float));

    // Encode 7.1 → B-format
    for (std::size_t s = 0; s < kSurroundChannels; ++s) {
        for (std::size_t n = 0; n < numSamples; ++n) {
            float sample = input[n * kSurroundChannels + s];
            for (std::size_t c = 0; c < kAmbiChannels; ++c) {
                output[c][n] += encGains_[s][c] * sample;
            }
        }
    }

    // Rotate B-format field by listener orientation
    Eigen::Matrix4f R = ambisonicsRotationMatrix(orientation);

    for (std::size_t n = 0; n < numSamples; ++n) {
        Eigen::Vector4f bfmt(output[0][n], output[1][n],
                             output[2][n], output[3][n]);
        Eigen::Vector4f rot = R * bfmt;
        for (std::size_t c = 0; c < kAmbiChannels; ++c)
            output[c][n] = rot[static_cast<Eigen::Index>(c)];
    }
}

} // namespace sht
