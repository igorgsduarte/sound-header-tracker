#pragma once
#include <vector>
#include <string>
#include <cstddef>

namespace sht {

// A single HRTF measurement at one (azimuth, elevation) position.
struct HRTFEntry {
    float azimuthDeg;    // horizontal angle, 0=front, positive=left
    float elevationDeg;  // vertical angle, 0=horizontal, positive=up
    std::vector<float> leftIR;   // left-ear impulse response
    std::vector<float> rightIR;  // right-ear impulse response
};

// ─────────────────────────────────────────────────────────────────────────────
// Loads HRTF datasets and provides nearest-neighbour + linear interpolation
// of impulse responses for arbitrary (azimuth, elevation) directions.
// ─────────────────────────────────────────────────────────────────────────────
class HRTFLoader {
public:
    HRTFLoader() = default;

    // Load a CIPIC-style dataset from a directory containing text files.
    // Returns true on success.
    bool loadCIPIC(const std::string& directory);

    // Load from a SOFA file (requires libmysofa or a compatible loader).
    // This is a stub that loads a synthetic dataset when no file is present.
    bool loadSOFA(const std::string& path);

    // Load a built-in synthetic dataset for offline testing when no external
    // HRTF file is available.
    void loadSynthetic();

    // Retrieve interpolated left/right impulse responses for the given
    // azimuth and elevation (degrees).  Uses bilinear interpolation between
    // the four nearest measurements.
    void getInterpolated(float azimuthDeg, float elevationDeg,
                         std::vector<float>& outLeft,
                         std::vector<float>& outRight) const;

    [[nodiscard]] bool isLoaded()   const noexcept { return !entries_.empty(); }
    [[nodiscard]] std::size_t irLength() const noexcept { return irLength_; }
    [[nodiscard]] const std::vector<HRTFEntry>& entries() const noexcept { return entries_; }

private:
    // Find the two nearest neighbours on the azimuth circle and interpolate.
    void nearestNeighbours(float azDeg, float elDeg,
                           const HRTFEntry*& e0, const HRTFEntry*& e1,
                           float& t) const noexcept;

    std::vector<HRTFEntry> entries_;
    std::size_t            irLength_{128};
};

} // namespace sht
