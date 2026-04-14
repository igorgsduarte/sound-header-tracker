#pragma once

#include "app/OperatingMode.h"

namespace usa {

// ─────────────────────────────────────────────────────────────────────────────
// MusicModePolicy
//
// Formalises the Music mode audio proposal as static constants and a runtime
// behaviour descriptor.  These values are the single source of truth consumed
// by the validator, the presenter layer and the pipeline.
//
// Audio proposal (F4-M1):
//   • Head-locked by default — the stereo image is centred on the listener
//     and does not shift when the head moves.
//   • Head-tracking is optional — enabling it switches to world-locked mode.
//   • No virtual audio device is required — Music mode accepts any stereo
//     (or mono) input.
//   • Binaural processing is always active but can be bypassed for A/B
//     comparison at any time without stopping the stream.
//   • Input channel count is flexible (1–8); the engine zero-pads to 7.1
//     internally so the existing Ambisonics path is reused unchanged.
// ─────────────────────────────────────────────────────────────────────────────
struct MusicModePolicy {
    // ── Static compile-time policy ────────────────────────────────────────────

    // Head orientation is ignored unless the user explicitly enables tracking.
    static constexpr bool kHeadLockedByDefault   = true;

    // Tracker connection is never mandatory in Music mode.
    static constexpr bool kTrackingRequired       = false;
    static constexpr bool kTrackingSupported      = true;

    // Virtual audio device is not required or recommended for Music mode.
    static constexpr bool kVirtualDeviceRequired     = false;
    static constexpr bool kVirtualDeviceRecommended  = false;

    // Preferred stereo input; flexible range accepted.
    static constexpr int  kPreferredInputChannels = 2;
    static constexpr int  kMinInputChannels       = 1;
    static constexpr int  kMaxInputChannels       = 8;

    // Binaural output is always stereo.
    static constexpr int  kOutputChannels         = 2;

    // The stream supports real-time bypass (pass-through) without restart.
    static constexpr bool kBypassSupported        = true;

    // ── Runtime behaviour descriptor ─────────────────────────────────────────

    bool headLocked    = kHeadLockedByDefault;  // false = world-locked with tracker
    bool trackingEnabled = false;               // opt-in per session
    bool bypassActive    = false;               // true = pass-through (no binaural)
    int  inputChannels   = kPreferredInputChannels;

    // Human-readable summary for display in settings / tooltips.
    [[nodiscard]] static const char* description() noexcept {
        return "Stereo input with optional binaural rendering and head tracking. "
               "Head-locked by default; no virtual device required.";
    }
};

} // namespace usa
