#pragma once

#include <memory>
#include <string>
#include <cstddef>

namespace sht {

// Wraps the BRT Library binaural rendering pipeline.
// Manages 8 omnidirectional sound sources at fixed 7.1 surround positions and
// one HRTF-based listener model. The process() method is RT-safe (no allocation,
// no mutex, no blocking I/O). All heavy setup is done in initialize().
//
// When SHT_HAS_BRT is not defined at compile time, every method is a no-op or
// returns false, and the caller falls back to the Ambisonics + BinauralRenderer
// path.
class BRTContext {
public:
    BRTContext();
    ~BRTContext();

    // Non-copyable, non-movable (holds internal BRT state)
    BRTContext(const BRTContext&)            = delete;
    BRTContext& operator=(const BRTContext&) = delete;
    BRTContext(BRTContext&&)                 = delete;
    BRTContext& operator=(BRTContext&&)      = delete;

    // Initialize the BRT engine with the given audio parameters.
    // Must be called before process(). Returns false if BRT is unavailable.
    bool initialize(double sampleRate, int bufferSize);

    // Load HRTF from a SOFA file via BRT's libmysofa reader.
    // Returns false when BRT is unavailable or the file fails validation.
    // The synthetic fallback is kept active until a successful load.
    bool loadSOFA(const std::string& path);

    // Enable or disable the near-field effect (distance-based ILD compensation).
    // Default: enabled. May be called at any time; takes effect on the next block.
    void setNearField(bool enabled) noexcept;

    // Set the listener's head radius (in meters) for ITD computation.
    // Pass circumference_cm / (200 * π) to convert from centimetres.
    // When a SOFA file is loaded the ITD from the file is used by default;
    // calling this overrides it with a Woodworth spherical-head model.
    // Default: 57 cm circumference → ~0.0907 m.
    void setHeadRadius(float radiusM) noexcept;

    // Enable or disable ITD (Interaural Time Difference) simulation.
    // Maps to BRT's EnableITDSimulation() / DisableITDSimulation().
    // Default: enabled. Disabling reduces CPU at the cost of localisation accuracy.
    void setITDEnabled(bool enabled) noexcept;

    // Enable or disable HRTF interpolation between measurement points.
    // Maps to BRT's EnableInterpolation() / DisableInterpolation().
    // Default: enabled (higher quality). Disabling reduces CPU usage.
    void setInterpolationEnabled(bool enabled) noexcept;

    // Update listener orientation from OpenTrack yaw/pitch/roll (degrees).
    // RT-safe: pure computation, no allocation, no mutex.
    void updateListenerOrientation(float yawDeg, float pitchDeg, float rollDeg) noexcept;

    // Process one audio block.
    //   input8ch  — 8-channel interleaved input (frames × 8 floats, 7.1 layout)
    //   outL/outR — mono output buffers of size `frames`
    //   frames    — number of sample frames (must equal bufferSize passed to initialize)
    // RT-safe: no heap alloc, no mutex, no blocking I/O.
    void process(const float* input8ch, float* outL, float* outR, std::size_t frames) noexcept;

    [[nodiscard]] bool isAvailable() const noexcept;
    [[nodiscard]] bool isHRTFLoaded() const noexcept;
    [[nodiscard]] bool isUsingFallback() const noexcept;
    [[nodiscard]] const std::string& lastError() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace sht
