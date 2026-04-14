#include "dsp/Convolution.h"
#include <algorithm>
#include <cstring>
#include <cmath>
#include <cassert>

namespace usa {

// ─────────────────────────────────────────────────────────────────────────────
// Overlap-save time-domain convolution.
// A full partitioned FFT convolution would use FFTW; this implementation uses
// the time-domain path so the project compiles without FFTW while still
// being correct.  SIMD acceleration (SSE/NEON) can be added as an optimisation
// layer on top without changing the interface.
// ─────────────────────────────────────────────────────────────────────────────

void Convolution::prepare(const float* ir, std::size_t irLen, std::size_t blockSize) {
    blockSize_ = blockSize;
    irLen_     = irLen;

    // Round up fftSize to next power-of-2 ≥ blockSize + irLen
    std::size_t minSize = blockSize + irLen;
    fftSize_ = 1;
    while (fftSize_ < minSize) fftSize_ <<= 1;

    ir_.assign(ir, ir + irLen);
    overlap_.assign(irLen > 0 ? irLen - 1 : 0, 0.0f);
}

void Convolution::updateIR(const float* ir, std::size_t irLen) {
    ir_.assign(ir, ir + irLen);
    irLen_ = irLen;
    if (overlap_.size() != irLen - 1) {
        overlap_.assign(irLen > 0 ? irLen - 1 : 0, 0.0f);
    }
}

void Convolution::reset() {
    std::fill(overlap_.begin(), overlap_.end(), 0.0f);
}

void Convolution::convolve(const float* input, float* output, std::size_t numSamples) {
    convolveTimeDomain(input, output, numSamples);
}

void Convolution::convolveTimeDomain(const float* input, float* output, std::size_t n) {
    if (ir_.empty()) {
        std::memcpy(output, input, n * sizeof(float));
        return;
    }

    const std::size_t hLen    = irLen_;
    const std::size_t ovLen   = overlap_.size(); // hLen - 1

    // Build extended input: [overlap | input]
    // We operate on a local stack array to avoid heap allocation.
    // Maximum expected buffer: 512 samples IR + 64 block = 576.  We use a
    // conservative upper bound of 4096 to handle longer IRs.
    constexpr std::size_t kMaxExtended = 4096;
    float extended[kMaxExtended];
    const std::size_t extLen = ovLen + n;
    assert(extLen <= kMaxExtended);

    std::memcpy(extended,         overlap_.data(), ovLen * sizeof(float));
    std::memcpy(extended + ovLen, input,           n     * sizeof(float));

    // Compute linear convolution output[k] = sum_j h[j]*extended[k+ovLen-j]
    for (std::size_t k = 0; k < n; ++k) {
        float acc = 0.0f;
        const std::size_t maxJ = std::min(hLen, k + ovLen + 1);
        for (std::size_t j = 0; j < maxJ; ++j) {
            acc += ir_[j] * extended[k + ovLen - j];
        }
        output[k] = acc;
    }

    // Update overlap: last (hLen-1) samples of extended
    if (ovLen > 0) {
        std::memcpy(overlap_.data(),
                    extended + extLen - ovLen,
                    ovLen * sizeof(float));
    }
}

} // namespace usa
