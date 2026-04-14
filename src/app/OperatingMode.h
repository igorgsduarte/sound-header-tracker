#pragma once

#include <string_view>

namespace sht {

enum class OperatingMode {
    Games,
    Music,
};

inline constexpr const char* toString(OperatingMode mode) noexcept {
    switch (mode) {
        case OperatingMode::Games: return "games";
        case OperatingMode::Music: return "music";
    }
    return "games";
}

[[nodiscard]] inline OperatingMode operatingModeFromString(std::string_view s) noexcept {
    if (s == "music") return OperatingMode::Music;
    return OperatingMode::Games;
}

} // namespace sht
