#include "util/Logger.h"

#include <cstdio>
#include <ctime>
#include <filesystem>
#include <string>

namespace sht {

Logger& Logger::instance() noexcept {
    static Logger sInstance;
    return sInstance;
}

Logger::~Logger() {
    if (logFile_) {
        std::fclose(logFile_);
        logFile_ = nullptr;
    }
}

bool Logger::openLogFile(const std::string& path) {
    std::lock_guard lock(mutex_);
    if (logFile_) {
        std::fclose(logFile_);
        logFile_ = nullptr;
    }
    // Create parent directories if they don't exist.
    try {
        const auto parent = std::filesystem::path(path).parent_path();
        if (!parent.empty()) {
            std::filesystem::create_directories(parent);
        }
    } catch (...) {}

#ifdef _WIN32
    fopen_s(&logFile_, path.c_str(), "a");
#else
    logFile_ = std::fopen(path.c_str(), "a");
#endif
    if (!logFile_) return false;

    // Write a session start marker.
    const std::time_t now = std::time(nullptr);
    char timebuf[32]{};
    std::tm tm_buf{};
#ifdef _WIN32
    localtime_s(&tm_buf, &now);
#else
    localtime_r(&now, &tm_buf);
#endif
    std::strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", &tm_buf);
    std::fprintf(logFile_, "\n=== SHT session started %s ===\n", timebuf);
    std::fflush(logFile_);
    return true;
}

void Logger::log(LogLevel level, std::string_view module, std::string_view message) {
    // Format timestamp: HH:MM:SS
    char timebuf[9]{};
    {
        const std::time_t now = std::time(nullptr);
        std::tm tm_buf{};
#ifdef _WIN32
        localtime_s(&tm_buf, &now);
#else
        localtime_r(&now, &tm_buf);
#endif
        std::snprintf(timebuf, sizeof(timebuf), "%02d:%02d:%02d",
                      tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec);
    }

    // Write to stderr (always).
    std::fprintf(stderr, "[%s][%s] %.*s: %.*s\n",
                 timebuf,
                 toString(level),
                 static_cast<int>(module.size()), module.data(),
                 static_cast<int>(message.size()), message.data());

    // Write Warning and Error entries to the log file.
    if (logFile_ && level >= LogLevel::Warning) {
        std::fprintf(logFile_, "[%s][%s] %.*s: %.*s\n",
                     timebuf,
                     toString(level),
                     static_cast<int>(module.size()), module.data(),
                     static_cast<int>(message.size()), message.data());
        std::fflush(logFile_);
    }

    // Store in ring buffer.
    {
        std::lock_guard lock(mutex_);
        ring_[head_] = Entry{level, std::string(module), std::string(message)};
        head_ = (head_ + 1) % kRingCapacity;
    }
    writeCount_.fetch_add(1, std::memory_order_relaxed);
}

std::array<Logger::Entry, Logger::kRingCapacity> Logger::snapshot() const {
    std::lock_guard lock(mutex_);
    return ring_;
}

} // namespace sht
