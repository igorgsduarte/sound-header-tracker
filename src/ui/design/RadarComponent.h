#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// SHT Spatial Radar Component
//
// Renders a 2-D overhead radar that shows:
//   • Head orientation (filled triangle arrow pointing in yaw direction)
//   • Active sound sources (dots sized by intensity, colored by index)
//   • Distance rings (decorative)
//   • Cardinal direction labels
//   • Greyed-out overlay when no valid tracker signal
// ─────────────────────────────────────────────────────────────────────────────

#include "imgui.h"
#include "ui/SpatialRadarViewModel.h"

namespace sht::ds {

// Draw the spatial radar into the current window at the current cursor position.
// size: bounding square (width == height); if 0 uses available width capped at 240.
void DrawSpatialRadar(const SpatialRadarViewModel& vm, float size = 0.0f);

} // namespace sht::ds
