#pragma once

#include "util/Orientation.h"
#include <cstdint>
#include <vector>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// Information about a single spatial sound source for radar visualization.
// ─────────────────────────────────────────────────────────────────────────────
struct SpatialSourceInfo {
    float    azimuthDeg   = 0.0f;    // -180 to 180, 0 = front, positive = left
    float    elevationDeg = 0.0f;    // -90 to 90, 0 = horizon, positive = up
    float    intensity    = 0.0f;    // 0.0 to 1.0 (loudness/distance)
    uint32_t colorRGBA    = 0xFFFFFFFF; // Visual identifier (RGBA packed)

    SpatialSourceInfo() = default;
    SpatialSourceInfo(float azimuth, float elevation, float intens, uint32_t color = 0xFFFFFFFF)
        : azimuthDeg(azimuth)
        , elevationDeg(elevation)
        , intensity(intens)
        , colorRGBA(color)
    {}
};

// ─────────────────────────────────────────────────────────────────────────────
// Maximum number of sound sources tracked in the radar visualization.
// Capped to bound memory copies between audio thread and UI.
// ─────────────────────────────────────────────────────────────────────────────
inline constexpr std::size_t kMaxRadarSources = 16;

// ─────────────────────────────────────────────────────────────────────────────
// View model for the spatial radar visualization component.
//
// This structure is a lightweight snapshot consumed by the UI at ~10-30 Hz.
// It contains:
//   • Head orientation from the tracker (yaw/pitch/roll)
//   • Active sound source positions and intensities
//   • Enable/disable state and tracker validity
// ─────────────────────────────────────────────────────────────────────────────
struct SpatialRadarViewModel {
    Orientation                   headOrientation;  // Current head yaw/pitch/roll
    HeadPosition                  headPosition;     // Current head x/y/z position (cm)
    std::vector<SpatialSourceInfo> sources;         // Up to kMaxRadarSources active sources
    bool                          enabled         = true;   // User toggle for radar display
    bool                          hasValidTracker = false;  // Grey out if no active tracker

    SpatialRadarViewModel() = default;

    // Clear all sources (called before repopulating from pipeline snapshot).
    void clearSources() noexcept { sources.clear(); }

    // Add a source if under the limit.
    bool addSource(const SpatialSourceInfo& src) {
        if (sources.size() >= kMaxRadarSources) return false;
        sources.push_back(src);
        return true;
    }
};

} // namespace sht
