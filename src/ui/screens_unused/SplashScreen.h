#pragma once

// ─────────────────────────────────────────────────────────────────────────────
// SplashScreen
//
// Fullscreen loading/validation view.  Displays the SHT wordmark, an animated
// progress bar, and a checklist of startup checks.
// Driven by SplashPresenter::viewModel().
// ─────────────────────────────────────────────────────────────────────────────

#include "ui/SplashPresenter.h"
#include "app/Validation.h"

namespace sht::screens {

// Render one frame of the splash screen.
// Call every ImGui frame while AppState is Splash or Validating.
// progress: animated 0..1 override (pass vm.progress or an external lerp value).
void RenderSplash(const SplashViewModel& vm,
                  const ValidationReport& report,
                  float                   progress,
                  bool&                   outExitRequested);

} // namespace sht::screens
