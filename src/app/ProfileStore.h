#pragma once

#include "app/ProfileModel.h"
#include "app/Validation.h"
#include <optional>
#include <string>
#include <vector>

namespace sht {

struct AppConfig;

class ProfileStore {
public:
    // Convert all ProfileConfig entries + EngineConfig in AppConfig to typed AppProfiles.
    [[nodiscard]] std::vector<AppProfile> loadAll(const AppConfig& config) const;

    // Find a profile by ID from a pre-loaded list.
    [[nodiscard]] static std::optional<AppProfile> findById(
        const std::vector<AppProfile>& profiles,
        const std::string& id) noexcept;

    // Get the active profile derived from AppConfig.
    [[nodiscard]] std::optional<AppProfile> activeProfile(const AppConfig& config) const;

    // Validate that a profile is internally consistent.
    [[nodiscard]] ValidationReport validate(const AppProfile& profile) const;
};

} // namespace sht
