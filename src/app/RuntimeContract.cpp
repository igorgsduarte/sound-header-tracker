#include "app/RuntimeContract.h"

namespace usa {

namespace {

const char* toString(ContractRequirement requirement) noexcept {
    switch (requirement) {
        case ContractRequirement::Required:     return "required";
        case ContractRequirement::Optional:     return "optional";
        case ContractRequirement::Prepared:     return "prepared";
        case ContractRequirement::Ignored:      return "ignored";
        case ContractRequirement::Inconsistent: return "inconsistent";
    }
    return "unknown";
}

} // namespace

const std::vector<RuntimeContractItem>& runtimeContract() {
    static const std::vector<RuntimeContractItem> kItems = {
        {
            "engine.audio.sample_rate",
            ContractRequirement::Required,
            "AudioEngine",
            "Defines the PortAudio stream sample rate.",
            "Must be positive and device-compatible before the stream opens.",
        },
        {
            "engine.audio.buffer_size",
            ContractRequirement::Required,
            "AudioEngine",
            "Defines the callback block size and must stay within the pre-allocated DSP limits.",
            "The current core supports 1..512 samples per callback block.",
        },
        {
            "engine.audio.input_device",
            ContractRequirement::Optional,
            "DeviceManager",
            "Selects the capture device; -1 resolves to the PortAudio default input device.",
            "Validated before stream open so CLI and future GUI get actionable failures.",
        },
        {
            "engine.audio.output_device",
            ContractRequirement::Optional,
            "DeviceManager",
            "Selects the playback device; -1 resolves to the PortAudio default output device.",
            "Validated before stream open so CLI and future GUI get actionable failures.",
        },
        {
            "engine.audio.input_channels",
            ContractRequirement::Required,
            "Ambisonics pipeline",
            "Declares the multi-channel input layout consumed by the current game pipeline.",
            "Phase 1 keeps the runtime contract fixed at 8 channels (7.1).",
        },
        {
            "engine.audio.output_channels",
            ContractRequirement::Required,
            "Binaural pipeline",
            "Declares the playback channel count exposed by the engine.",
            "Phase 1 makes the previously decorative field explicit: the binaural renderer requires 2 channels.",
        },
        {
            "engine.tracking.host",
            ContractRequirement::Optional,
            "OpenTrackUDP",
            "Specifies the IPv4 bind host used by the UDP listener.",
            "Defaults to 127.0.0.1 and is now part of the real bootstrap contract.",
        },
        {
            "engine.tracking.port",
            ContractRequirement::Required,
            "OpenTrackUDP",
            "Specifies the UDP port used by the listener thread.",
            "Must be in the 1..65535 range before bootstrap proceeds.",
        },
        {
            "engine.tracking.prediction_horizon_ms",
            ContractRequirement::Optional,
            "MotionPredictor",
            "Controls the forward prediction window applied to incoming tracker samples.",
            "Negative values are invalid; large values are allowed but warned about.",
        },
        {
            "engine.hrtf.path",
            ContractRequirement::Optional,
            "HRTFLoader",
            "Points to a CIPIC directory or SOFA asset for HRTF loading.",
            "An empty or missing path falls back to the synthetic dataset.",
        },
        {
            "app.debug_logging",
            ContractRequirement::Optional,
            "CLI shell",
            "Enables periodic runtime diagnostics on stderr while the engine runs.",
            "Kept outside the engine section so GUI and CLI preferences can evolve independently.",
        },
        {
            "app.windows.preferred_gui_stack",
            ContractRequirement::Prepared,
            "Desktop product layer",
            "Records the Windows-first GUI stack decision for the next product phases.",
            "Phase 1 standardises on Qt 6 Widgets over a C++ backend without adding GUI dependencies yet.",
        },
        {
            "profiles.active_profile_id",
            ContractRequirement::Prepared,
            "Application services",
            "Identifies the profile that should become active when the product shell is introduced.",
            "Phase 1 persists the placeholder contract without changing the current audio pipeline.",
        },
        {
            "profiles.items[].mode",
            ContractRequirement::Prepared,
            "Application services",
            "Reserves per-profile mode metadata for future Music/Games product modes.",
            "Stored now so config migrations do not have to reshape profile objects again later.",
        },
    };

    return kItems;
}

void printRuntimeContract(FILE* stream) {
    std::fprintf(stream, "%-34s %-12s %-22s %s\n", "Key", "Requirement", "Owner", "Behavior");
    std::fprintf(stream, "--------------------------------------------------------------------------------------------------------------\n");

    for (const auto& item : runtimeContract()) {
        std::fprintf(stream,
                     "%-34s %-12s %-22s %s\n",
                     item.key.c_str(),
                     toString(item.requirement),
                     item.owner.c_str(),
                     item.behavior.c_str());

        if (!item.notes.empty()) {
            std::fprintf(stream, "  note: %s\n", item.notes.c_str());
        }
    }
}

} // namespace usa
