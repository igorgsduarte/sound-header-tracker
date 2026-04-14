#pragma once

#include <string>
#include <vector>

namespace usa {

// ─────────────────────────────────────────────────────────────────────────────
// GameOnboarding (F4-G2)
//
// Static onboarding guides for each supported game.  Each guide contains a
// list of ordered steps that walk the user through the one-time setup needed
// to route the game's audio through the spatial engine (virtual cable, in-game
// audio settings, opentrack config).
//
// Guides are populated by GameOnboardingCatalog::all() and looked up by gameId.
// ─────────────────────────────────────────────────────────────────────────────

struct OnboardingStep {
    int         stepNumber  = 0;
    std::string heading;       // Short headline, e.g. "Install a virtual audio cable"
    std::string instructions;  // Detailed paragraph shown in the UI
    std::string downloadUrl;   // Optional; non-empty = show a "Download" button
    std::string installCommand; // Optional; non-empty = show an "Open Terminal" button
    bool        requiresRestart = false;  // Step requires game/OS restart
};

struct GameOnboardingGuide {
    std::string                  gameId;    // e.g. "iracing", "acc"
    std::string                  gameName;  // Human-readable, e.g. "iRacing"
    std::string                  gameIcon;  // Optional resource path / emoji
    std::vector<OnboardingStep>  steps;
};

// ─────────────────────────────────────────────────────────────────────────────
// GameOnboardingCatalog
//
// Central registry of all per-game onboarding guides.
// ─────────────────────────────────────────────────────────────────────────────
class GameOnboardingCatalog {
public:
    // Returns the full list of onboarding guides.
    [[nodiscard]] static const std::vector<GameOnboardingGuide>& all();

    // Looks up a guide by gameId.  Returns nullptr if not found.
    [[nodiscard]] static const GameOnboardingGuide* find(const std::string& gameId);
};

} // namespace usa
