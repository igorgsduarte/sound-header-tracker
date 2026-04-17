#include "app/GameOnboarding.h"

#include <algorithm>

namespace sht {

// Platform-specific install commands surfaced as "Open Terminal" actions.
#if defined(_WIN32)
static constexpr const char* kFlexASIOInstallCmd  = "winget install dechamps.FlexASIO";
static constexpr const char* kOpenTrackInstallCmd = "winget install opentrack.opentrack";
#else
static constexpr const char* kFlexASIOInstallCmd  = "";
static constexpr const char* kOpenTrackInstallCmd = "";
#endif

// ─────────────────────────────────────────────────────────────────────────────
// iRacing onboarding guide
// ─────────────────────────────────────────────────────────────────────────────
static GameOnboardingGuide makeIRacingGuide() {
    GameOnboardingGuide g;
    g.gameId   = "iracing";
    g.gameName = "iRacing";
    g.gameIcon = "🏎";

    g.steps.push_back({1,
        "Install FlexASIO (ultra-low-latency ASIO bridge)",
        "SHT uses FlexASIO to capture game audio and render binaural output "
        "with 3–12 ms end-to-end latency — no kernel driver required.\n\n"
        "FlexASIO is free, open-source (MIT), and runs entirely in user mode. "
        "Download and run the installer, then restart this setup wizard.",
        "https://github.com/dechamps/FlexASIO/releases",
        kFlexASIOInstallCmd,
        false});

    g.steps.push_back({2,
        "Set iRacing audio output to ASIO (FlexASIO)",
        "Open iRacing Options → Audio.\n"
        "1. Set 'Sound Device' to 'FlexASIO' (it appears after FlexASIO is installed).\n"
        "2. Set 'Sound Mode' to '7.1 Surround'.\n"
        "3. Keep 'Engine Sound' and 'Spotter' enabled as desired.\n"
        "4. Click OK and restart iRacing.\n\n"
        "SHT intercepts the ASIO stream via FlexASIO loopback — no virtual "
        "cable or separate routing software needed.",
        "",
        "",
        true});

    g.steps.push_back({3,
        "Configure opentrack for head tracking (optional)",
        "Download and install opentrack.  In opentrack:\n"
        "1. Set Input to your head-tracking hardware (e.g. Tobii, AITrack, Hatire).\n"
        "2. Set Output to 'UDP over network' (FaceTrackNoIR protocol).\n"
        "3. Set Host to 127.0.0.1 and Port to 4242 (matching the app's defaults).\n"
        "4. Click Start in opentrack.\n\n"
        "If you don't have a tracker, the engine works in head-locked mode "
        "and still provides full binaural rendering.",
        "https://github.com/opentrack/opentrack/releases",
        kOpenTrackInstallCmd,
        false});

    g.steps.push_back({4,
        "Select the ASIO device in SHT",
        "In the app's Device Picker:\n"
        "1. Set Backend to 'ASIO'.\n"
        "2. Select 'FlexASIO' as the ASIO driver.\n"
        "3. Output (headphones): choose your headphones or headset.\n"
        "4. Click 'Apply' to start the spatial engine.",
        "",
        "",
        false});

    g.steps.push_back({5,
        "Launch iRacing and start a session",
        "Join any practice, qualifying, or race session.  The spatial audio "
        "engine will intercept the 7.1 output in real time and render it as "
        "binaural audio.  You should hear positional engine sounds, crowd, "
        "and spotter from the correct directions.\n\n"
        "Use the 'A/B Bypass' button in the app to compare the spatial "
        "rendering against the raw stereo signal.",
        "",
        "",
        false});

    return g;
}

// ─────────────────────────────────────────────────────────────────────────────
// Assetto Corsa Competizione (ACC) onboarding guide
// ─────────────────────────────────────────────────────────────────────────────
static GameOnboardingGuide makeACCGuide() {
    GameOnboardingGuide g;
    g.gameId   = "acc";
    g.gameName = "Assetto Corsa Competizione";
    g.gameIcon = "🏁";

    g.steps.push_back({1,
        "Install FlexASIO (ultra-low-latency ASIO bridge)",
        "SHT uses FlexASIO to capture ACC's surround audio and render binaural "
        "output with 3–12 ms end-to-end latency.  FlexASIO is free, open-source "
        "(MIT), and requires no kernel driver.\n\n"
        "Download and run the FlexASIO installer, then continue this guide.",
        "https://github.com/dechamps/FlexASIO/releases",
        kFlexASIOInstallCmd,
        false});

    g.steps.push_back({2,
        "Set ACC audio output to ASIO (FlexASIO)",
        "Open ACC → Settings → Audio.\n"
        "1. Set 'Audio Device' to 'FlexASIO'.\n"
        "2. Set 'Speakers' configuration to '7.1 Surround'.\n"
        "3. Increase 'Master Volume' and individual channels to taste.\n"
        "4. Click Apply and restart ACC.",
        "",
        "",
        true});

    g.steps.push_back({3,
        "Configure opentrack (optional)",
        "Follow the same opentrack steps as for iRacing (step 3 in the "
        "iRacing guide).  ACC also natively supports head tracking via "
        "TrackIR; the app's opentrack UDP integration is the recommended "
        "path for non-TrackIR hardware.",
        "https://github.com/opentrack/opentrack/releases",
        kOpenTrackInstallCmd,
        false});

    g.steps.push_back({4,
        "Select the ASIO device in SHT",
        "In the app's Device Picker:\n"
        "1. Set Backend to 'ASIO'.\n"
        "2. Select 'FlexASIO' as the ASIO driver.\n"
        "3. Output: choose your headphones.\n"
        "4. Select the 'ACC' preset for tuned elevation and width parameters.\n"
        "5. Click 'Apply'.",
        "",
        "",
        false});

    g.steps.push_back({5,
        "Start an ACC session",
        "Launch a Practice or Race session.  You should immediately notice "
        "accurate positional audio: engine directly ahead, kerbs below and "
        "to the sides, and crowd filling the full hemisphere.\n\n"
        "Tip: toggle the 'Rear elevation' preset parameter if the rear "
        "sound stage feels too high or too low.",
        "",
        "",
        false});

    return g;
}

// ─────────────────────────────────────────────────────────────────────────────
// Catalog implementation
// ─────────────────────────────────────────────────────────────────────────────
const std::vector<GameOnboardingGuide>& GameOnboardingCatalog::all() {
    static const std::vector<GameOnboardingGuide> kGuides = {
        makeIRacingGuide(),
        makeACCGuide(),
    };
    return kGuides;
}

const GameOnboardingGuide* GameOnboardingCatalog::find(const std::string& gameId) {
    for (const auto& g : all()) {
        if (g.gameId == gameId) return &g;
    }
    return nullptr;
}

} // namespace sht
