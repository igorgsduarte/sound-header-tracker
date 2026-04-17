#pragma once

#include <array>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>
#include <string_view>

namespace sht {

enum class LogLevel { Debug, Info, Warning, Error };

[[nodiscard]] inline const char* toString(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::Debug:   return "DEBUG";
        case LogLevel::Info:    return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error:   return "ERROR";
    }
    return "?";
}

// ─────────────────────────────────────────────────────────────────────────────
// Logger
//
// Thread-safe structured logger that writes to stderr and retains the last
// kRingCapacity entries in a ring buffer for UI diagnostics panels.
// Use the module macros (SHT_LOG_*) rather than calling Logger directly.
// ─────────────────────────────────────────────────────────────────────────────
class Logger {
public:
    static constexpr std::size_t kRingCapacity = 256;

    struct Entry {
        LogLevel    level;
        std::string module;  // e.g. "[AudioEngine]"
        std::string message;
    };

    // Singleton accessor.
    [[nodiscard]] static Logger& instance() noexcept;

    // Write a log entry.
    void log(LogLevel level, std::string_view module, std::string_view message);

    // Copy the ring buffer snapshot (most recent kRingCapacity entries).
    [[nodiscard]] std::array<Entry, kRingCapacity> snapshot() const;

    // Number of entries written since startup.
    [[nodiscard]] std::size_t totalWritten() const noexcept {
        return writeCount_.load(std::memory_order_relaxed);
    }

private:
    Logger() = default;

    mutable std::mutex                   mutex_;
    std::array<Entry, kRingCapacity>     ring_{};
    std::size_t                          head_{0};
    std::atomic<std::size_t>             writeCount_{0};
};

// ─────────────────────────────────────────────────────────────────────────────
// Convenience macros — use these throughout the codebase.
// ─────────────────────────────────────────────────────────────────────────────
// NOLINTNEXTLINE — macros are the intended API here
#define SHT_LOG(level, module, msg) \
    ::sht::Logger::instance().log(level, module, msg)

#define SHT_LOG_DEBUG(module, msg)   SHT_LOG(::sht::LogLevel::Debug,   module, msg)
#define SHT_LOG_INFO(module, msg)    SHT_LOG(::sht::LogLevel::Info,    module, msg)
#define SHT_LOG_WARN(module, msg)    SHT_LOG(::sht::LogLevel::Warning, module, msg)
#define SHT_LOG_ERROR(module, msg)   SHT_LOG(::sht::LogLevel::Error,   module, msg)

} // namespace sht
