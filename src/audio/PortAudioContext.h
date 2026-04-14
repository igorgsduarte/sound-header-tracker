#pragma once

#include <string>

namespace usa {

class PortAudioContext {
public:
    PortAudioContext() = default;
    ~PortAudioContext();

    bool initialize();
    void terminate();

    [[nodiscard]] bool isInitialized() const noexcept { return initialized_; }
    [[nodiscard]] const std::string& lastError() const noexcept { return lastError_; }

private:
    bool        initialized_{false};
    std::string lastError_;
};

} // namespace usa
