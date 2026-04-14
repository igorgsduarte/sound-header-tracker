#include "hrtf/HRTFLoader.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <numbers>

namespace usa {

// ─────────────────────────────────────────────────────────────────────────────
// Synthetic HRTF dataset
// Builds a simple head-shadow model for testing without real HRTF files.
// ─────────────────────────────────────────────────────────────────────────────

static std::vector<float> makeHeadShadowIR(float azimuthDeg,
                                           float /*elevationDeg*/,
                                           bool  left,
                                           std::size_t len,
                                           float sampleRate = 48000.0f) {
    std::vector<float> ir(len, 0.0f);

    // Azimuth: 0=front, +90=left, -90=right (same convention as CIPIC)
    float az = azimuthDeg * static_cast<float>(std::numbers::pi) / 180.0f;

    // ITD: interaural time difference (Woodworth formula)
    constexpr float headRadius = 0.0875f; // metres
    constexpr float soundSpeed = 343.0f;  // m/s
    float itdSec = (headRadius / soundSpeed) * (az + std::sin(az));
    float delaySamples = itdSec * sampleRate;
    if (!left) delaySamples = -delaySamples;
    int   delay = std::clamp(static_cast<int>(std::round(delaySamples)), 0, static_cast<int>(len) - 1);

    // ILD: simple cosine-based gain
    float ild = left ? std::cos((az - static_cast<float>(std::numbers::pi) / 2.0f) / 2.0f)
                     : std::cos((az + static_cast<float>(std::numbers::pi) / 2.0f) / 2.0f);
    ild = std::clamp(std::abs(ild), 0.3f, 1.0f);

    // Dirac impulse at delay position with ILD gain
    ir[static_cast<std::size_t>(delay)] = ild;

    // Simple low-pass to simulate pinna filtering (exponential decay)
    for (std::size_t i = 1; i < len; ++i) {
        ir[i] += ir[i - 1] * 0.05f;
    }
    return ir;
}

// ─────────────────────────────────────────────────────────────────────────────

void HRTFLoader::loadSynthetic() {
    entries_.clear();
    irLength_ = 128;

    // Build a grid: every 15° azimuth, every 30° elevation
    for (int el = -60; el <= 90; el += 30) {
        for (int az = -180; az < 180; az += 15) {
            HRTFEntry e;
            e.azimuthDeg   = static_cast<float>(az);
            e.elevationDeg = static_cast<float>(el);
            e.leftIR  = makeHeadShadowIR(e.azimuthDeg, e.elevationDeg, true,  irLength_);
            e.rightIR = makeHeadShadowIR(e.azimuthDeg, e.elevationDeg, false, irLength_);
            entries_.push_back(std::move(e));
        }
    }
}

bool HRTFLoader::loadCIPIC(const std::string& directory) {
    // CIPIC stores data as text files: hrir_final.mat converted to CSV.
    // Each file line: azimuth elevation left_ir[0..N] right_ir[0..N]
    std::string path = directory + "/hrtf_data.csv";
    std::ifstream file(path);
    if (!file.is_open()) {
        std::fprintf(stderr, "[HRTF] Cannot open CIPIC file: %s — using synthetic\n",
                     path.c_str());
        loadSynthetic();
        return false;
    }
    entries_.clear();
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        HRTFEntry e;
        ss >> e.azimuthDeg >> e.elevationDeg;
        float v;
        std::vector<float> combined;
        while (ss >> v) combined.push_back(v);
        if (combined.size() < 2) continue;
        irLength_  = combined.size() / 2;
        e.leftIR   = std::vector<float>(combined.begin(), combined.begin() + static_cast<std::ptrdiff_t>(irLength_));
        e.rightIR  = std::vector<float>(combined.begin() + static_cast<std::ptrdiff_t>(irLength_), combined.end());
        entries_.push_back(std::move(e));
    }
    if (entries_.empty()) {
        loadSynthetic();
        return false;
    }
    return true;
}

bool HRTFLoader::loadSOFA(const std::string& path) {
    // Real SOFA loading requires libmysofa (optional dependency).
    // Fallback to synthetic dataset.
    std::fprintf(stderr, "[HRTF] SOFA loading not compiled in — using synthetic (path=%s)\n",
                 path.c_str());
    loadSynthetic();
    return false;
}

// ─────────────────────────────────────────────────────────────────────────────
// Interpolation
// ─────────────────────────────────────────────────────────────────────────────

void HRTFLoader::nearestNeighbours(float azDeg, float elDeg,
                                    const HRTFEntry*& e0,
                                    const HRTFEntry*& e1,
                                    float&            t) const noexcept {
    if (entries_.empty()) { e0 = e1 = nullptr; t = 0.0f; return; }

    // Distance metric: weighted Euclidean on az/el sphere
    auto dist = [&](const HRTFEntry& e) {
        float da = e.azimuthDeg   - azDeg;
        float de = e.elevationDeg - elDeg;
        return da * da + de * de;
    };

    std::size_t idx0 = 0, idx1 = 0;
    float d0 = std::numeric_limits<float>::max();
    float d1 = std::numeric_limits<float>::max();

    for (std::size_t i = 0; i < entries_.size(); ++i) {
        float d = dist(entries_[i]);
        if (d < d0) {
            idx1 = idx0; d1 = d0;
            idx0 = i;    d0 = d;
        } else if (d < d1) {
            idx1 = i; d1 = d;
        }
    }

    e0 = &entries_[idx0];
    e1 = &entries_[idx1];
    float total = d0 + d1;
    t  = (total > 1e-6f) ? d0 / total : 0.0f;
}

void HRTFLoader::getInterpolated(float azimuthDeg, float elevationDeg,
                                  std::vector<float>& outLeft,
                                  std::vector<float>& outRight) const {
    const HRTFEntry* e0 = nullptr;
    const HRTFEntry* e1 = nullptr;
    float t = 0.0f;
    nearestNeighbours(azimuthDeg, elevationDeg, e0, e1, t);

    if (!e0) {
        outLeft.assign(irLength_, 0.0f);
        outRight.assign(irLength_, 0.0f);
        if (!outLeft.empty()) outLeft[0] = outRight[0] = 1.0f; // identity
        return;
    }
    if (!e1 || e0 == e1) {
        outLeft  = e0->leftIR;
        outRight = e0->rightIR;
        return;
    }

    // Linear blend
    std::size_t len = std::min({outLeft.size(), e0->leftIR.size(), e1->leftIR.size()});
    if (len == 0) len = irLength_;
    outLeft .resize(len);
    outRight.resize(len);

    float w0 = 1.0f - t;
    float w1 = t;
    for (std::size_t i = 0; i < len; ++i) {
        outLeft[i]  = w0 * e0->leftIR[i]  + w1 * e1->leftIR[i];
        outRight[i] = w0 * e0->rightIR[i] + w1 * e1->rightIR[i];
    }
}

} // namespace usa
