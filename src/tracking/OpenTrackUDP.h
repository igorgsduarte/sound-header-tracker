#pragma once
#include <atomic>
#include <string>
#include <thread>
#include "util/Orientation.h"

namespace sht {

// Receives OpenTrack orientation packets over UDP and exposes the latest
// orientation through a lock-free atomic variable.
class OpenTrackUDP {
public:
    OpenTrackUDP() = default;
    ~OpenTrackUDP();

    // Start the listener thread on the given host/port.
    bool start(const std::string& host, uint16_t port);

    // Stop the listener thread and close the socket.
    void stop();

    // Thread-safe: read the latest orientation (degrees).
    [[nodiscard]] Orientation getOrientation() const noexcept;

    // Thread-safe: read the latest head position (centimetres).
    [[nodiscard]] HeadPosition getPosition() const noexcept;

    // Thread-safe: the generation counter incremented with each received UDP packet.
    // The audio callback uses this to detect tracker silence without locking.
    [[nodiscard]] uint32_t lastPacketGeneration() const noexcept {
        return orientationState_.generation.load(std::memory_order_relaxed);
    }

    [[nodiscard]] bool isRunning() const noexcept { return running_.load(std::memory_order_acquire); }

public:
#ifdef _WIN32
    using SocketType = uintptr_t; // SOCKET
    static constexpr uintptr_t kInvalidSocket = ~uintptr_t{0};
#else
    using SocketType = int;
    static constexpr int kInvalidSocket = -1;
#endif

private:
    void listenerLoop();

    std::atomic<bool>        running_{false};
    std::thread              thread_;

    // Orientation stored as six packed floats (position + rotation) guarded by a
    // generation counter seqlock.  Readers spin until the generation is even (stable).
    struct alignas(16) AtomicOrientation {
        std::atomic<float>    yaw{0.0f};
        std::atomic<float>    pitch{0.0f};
        std::atomic<float>    roll{0.0f};
        std::atomic<float>    x{0.0f};   // lateral, cm
        std::atomic<float>    y{0.0f};   // vertical, cm
        std::atomic<float>    z{0.0f};   // depth, cm
        std::atomic<uint32_t> generation{0};
    };
    AtomicOrientation orientationState_;

    SocketType sock_{kInvalidSocket};
    std::string host_{"127.0.0.1"};
    uint16_t   port_{4242};

#ifdef _WIN32
    // Track whether WSAStartup was successfully called, to avoid calling
    // WSACleanup without a matching WSAStartup.
    bool wsaInitialized_{false};
#endif
};

} // namespace sht
