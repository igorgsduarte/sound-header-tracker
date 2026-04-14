#include "app/GameOnboarding.h"

#include <algorithm>

namespace sht {

// Platform-specific install commands surfaced as "Open Terminal" actions.
#if defined(_WIN32)
static constexpr const char* kVirtualCableInstallCmd = "winget install VBAudioSoftware.VB-CABLE";
static constexpr const char* kOpenTrackInstallCmd    = "winget install opentrack.opentrack";
#elif defined(__APPLE__)
static constexpr const char* kVirtualCableInstallCmd = "brew install blackhole-16ch";
static constexpr const char* kOpenTrackInstallCmd    = "";   // no official brew formula
#else
static constexpr const char* kVirtualCableInstallCmd = "";
static constexpr const char* kOpenTrackInstallCmd    = "";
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
        "Install a virtual audio cable",
        "The spatial engine intercepts the game's 7.1 surround output and "
        "renders it as binaural audio for headphones.  To do this, a virtual "
        "audio device must appear in Windows/macOS as an 8-channel input.\n\n"
        "Windows: Install VB-Audio Virtual Cable (free) or BlackHole 16ch (macOS).\n"
        "After installation, a new recording device named 'CABLE Input' or "
        "'BlackHole 16ch' will appear in your sound settings.",
        "https://vb-audio.com/Cable/",
        kVirtualCableInstallCmd,
        true});

    g.steps.push_back({2,
        "Set iRacing audio output to 7.1 Surround",
        "Open iRacing Options → Audio.\n"
        "1. Set 'Sound Device' to the virtual cable you installed "
        "(e.g. 'CABLE Input' or 'BlackHole 16ch').\n"
        "2. Set 'Sound Mode' to '7.1 Surround'.\n"
        "3. Enable 'Engine Sound' and 'Spotter' if desired.\n"
        "4. Click OK and restart iRacing.",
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
        "Select devices in SHT",
        "In the app's Device Picker:\n"
        "1. Output (headphones): choose your headphones or headset.\n"
        "2. Input (source): choose the virtual cable you installed.\n"
        "3. Verify that 8 input channels are detected (shown in the input label).\n"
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
        "Install a virtual audio cable",
        "Same as iRacing: install VB-Audio Virtual Cable (Windows) or "
        "BlackHole 16ch (macOS) to create an 8-channel virtual recording device.\n\n"
        "After installation, verify the device appears in your OS sound settings "
        "as a recording/input device with at least 8 channels.",
        "https://vb-audio.com/Cable/",
        kVirtualCableInstallCmd,
        true});

    g.steps.push_back({2,
        "Set ACC audio output to the virtual cable",
        "Open ACC → Settings → Audio.\n"
        "1. Set 'Audio Device' to the virtual cable "
        "(e.g. 'CABLE Input' or 'BlackHole 16ch').\n"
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
        "Select devices in SHT",
        "In the app's Device Picker:\n"
        "1. Output: choose your headphones.\n"
        "2. Input: choose the virtual cable.\n"
        "3. Select the 'ACC' preset for tuned elevation and width parameters.\n"
        "4. Click 'Apply'.",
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
