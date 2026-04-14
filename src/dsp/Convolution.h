#pragma once
#include <vector>
#include <cstddef>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// Overlap-add partitioned FFT convolution.
// Designed for real-time audio: convolve() must not allocate.
// Call prepare() once during initialisation to set up all internal buffers.
// ─────────────────────────────────────────────────────────────────────────────
class Convolution {
public:
    Convolution() = default;

    // Prepare the engine for a given IR length and block size.
    // ir        – impulse response samples (mono)
    // irLen     – number of IR samples
    // blockSize – audio block size (must be power of 2 and ≤ fftSize/2)
    void prepare(const float* ir, std::size_t irLen, std::size_t blockSize);

    // Replace the impulse response (can be called from a non-RT thread;
    // internally double-buffered).
    void updateIR(const float* ir, std::size_t irLen);

    // Process one block of blockSize samples in-place.
    // NO heap allocation inside.
    void convolve(const float* input, float* output, std::size_t numSamples);

    // Reset internal state (call when audio engine restarts).
    void reset();

    [[nodiscard]] std::size_t blockSize()  const noexcept { return blockSize_; }
    [[nodiscard]] std::size_t fftSize()    const noexcept { return fftSize_; }

private:
    // Naive time-domain convolution used as fallback when IR is short.
    void convolveTimeDomain(const float* input, float* output, std::size_t n);

    std::size_t blockSize_{0};
    std::size_t fftSize_{0};
    std::size_t irLen_{0};

    // Time-domain IR (kept as fallback / when FFTW is absent)
    std::vector<float> ir_;
    // Overlap-save history buffer (length = irLen-1)
    std::vector<float> overlap_;
};

} // namespace sht
