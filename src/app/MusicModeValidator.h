#pragma once

#include "app/Config.h"
#include "app/MusicModePolicy.h"
#include "app/Validation.h"
#include "audio/DeviceManager.h"

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// MusicModeValidator (F4-M5)
//
// Dedicated validator for Music mode.  Enforces the MusicModePolicy contract:
//   • Does NOT require or check for a head tracker.
//   • Does NOT require a virtual audio device.
//   • Accepts 1–8 input channels (flexible).
//   • Only requires a working stereo output device.
//   • Treats missing HRTF as a non-blocking warning (fallback is acceptable).
//
// This is intentionally separate from DependencyValidator, which applies a
// Games-first set of rules and would produce false blocking errors when the
// user is in Music mode.
// ─────────────────────────────────────────────────────────────────────────────
class MusicModeValidator {
public:
    [[nodiscard]] ValidationReport validate(const AppConfig&    config,
                                             const DeviceManager& deviceManager) const;
};

} // namespace sht
