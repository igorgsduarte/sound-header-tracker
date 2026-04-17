#include "tracking/OpenTrackUDP.h"

#include <cstring>
#include <cstdio>
#include <cerrno>
#include <cmath>
#include <limits>

#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <winsock2.h>
#  include <ws2tcpip.h>
#  pragma comment(lib, "ws2_32.lib")
using socklen_t = int;
#else
#  include <sys/types.h>
#  include <sys/socket.h>
#  include <netinet/in.h>
#  include <arpa/inet.h>
#  include <unistd.h>
#  include <fcntl.h>
#endif

namespace sht {

namespace {

// Valid orientation ranges (degrees) to prevent malicious or corrupted data.
// These limits are generous to accommodate various tracking systems.
constexpr float kMaxYawDeg   = 360.0f;
constexpr float kMaxPitchDeg = 180.0f;
constexpr float kMaxRollDeg  = 180.0f;

// Validate that an orientation value is within acceptable bounds and is not NaN/Inf.
[[nodiscard]] bool isValidOrientation(float yaw, float pitch, float roll) noexcept {
    // Check for NaN or Inf
    if (!std::isfinite(yaw) || !std::isfinite(pitch) || !std::isfinite(roll)) {
        return false;
    }
    // Check reasonable bounds
    if (std::abs(yaw) > kMaxYawDeg ||
        std::abs(pitch) > kMaxPitchDeg ||
        std::abs(roll) > kMaxRollDeg) {
        return false;
    }
    return true;
}

bool resolveBindHost(const std::string& host, sockaddr_in& addr) {
    addr = {};
    addr.sin_family = AF_INET;

    if (host.empty() || host == "*" || host == "0.0.0.0") {
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        return true;
    }

    const std::string resolvedHost = (host == "localhost") ? "127.0.0.1" : host;
#ifdef _WIN32
    return InetPtonA(AF_INET, resolvedHost.c_str(), &addr.sin_addr) == 1;
#else
    return ::inet_pton(AF_INET, resolvedHost.c_str(), &addr.sin_addr) == 1;
#endif
}

#ifdef _WIN32
void closeSocket(uintptr_t s) { if (s != static_cast<uintptr_t>(INVALID_SOCKET)) ::closesocket(static_cast<SOCKET>(s)); }
#else
void closeSocket(int s) { if (s >= 0) ::close(s); }
#endif

} // anonymous namespace

// ---------------------------------------------------------------------------

OpenTrackUDP::~OpenTrackUDP() {
    stop();
}

bool OpenTrackUDP::start(const std::string& host, uint16_t port) {
    if (running_.load()) return true;

    host_ = host.empty() ? "0.0.0.0" : host;
    port_ = port;

#ifdef _WIN32
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::fprintf(stderr, "[OpenTrack] WSAStartup failed\n");
        return false;
    }
    wsaInitialized_ = true;

    SOCKET s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        std::fprintf(stderr, "[OpenTrack] socket() failed\n");
        WSACleanup();
        wsaInitialized_ = false;
        return false;
    }
    sock_ = static_cast<SocketType>(s);
#else
    sock_ = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock_ < 0) {
        std::fprintf(stderr, "[OpenTrack] socket() failed: %s\n", strerror(errno));
        return false;
    }
#endif

    // Allow address reuse
    int opt = 1;
#ifdef _WIN32
    ::setsockopt(static_cast<SOCKET>(sock_), SOL_SOCKET, SO_REUSEADDR,
                 reinterpret_cast<const char*>(&opt), sizeof(opt));
#else
    ::setsockopt(sock_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    // Set non-blocking so we can poll the running_ flag
    ::fcntl(sock_, F_SETFL, O_NONBLOCK);
#endif

    struct sockaddr_in addr{};
    if (!resolveBindHost(host, addr)) {
        std::fprintf(stderr, "[OpenTrack] invalid bind host: %s\n", host.c_str());
        closeSocket(sock_);
        sock_ = kInvalidSocket;
#ifdef _WIN32
        WSACleanup();
        wsaInitialized_ = false;
#endif
        return false;
    }
    host_ = host.empty() ? "0.0.0.0" : host;
    addr.sin_port = htons(port_);

#ifdef _WIN32
    if (::bind(static_cast<SOCKET>(sock_), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::fprintf(stderr, "[OpenTrack] bind() failed\n");
        closeSocket(sock_);
        sock_ = kInvalidSocket;
        WSACleanup();
        wsaInitialized_ = false;
        return false;
    }
    // Set receive timeout 100 ms so thread can check running_ flag
    DWORD tv = 100;
    ::setsockopt(static_cast<SOCKET>(sock_), SOL_SOCKET, SO_RCVTIMEO,
                 reinterpret_cast<const char*>(&tv), sizeof(tv));
#else
    if (::bind(sock_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::fprintf(stderr, "[OpenTrack] bind() failed: %s\n", strerror(errno));
        closeSocket(sock_);
        sock_ = kInvalidSocket;
        return false;
    }
    // Set receive timeout 100 ms
    struct timeval tv{};
    tv.tv_sec  = 0;
    tv.tv_usec = 100000;
    ::setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif

    running_.store(true, std::memory_order_release);
    thread_ = std::thread(&OpenTrackUDP::listenerLoop, this);
    std::fprintf(stderr, "[OpenTrack] Listening on %s:%u\n", host_.c_str(), port_);
    return true;
}

void OpenTrackUDP::stop() {
    running_.store(false, std::memory_order_release);
    closeSocket(sock_);
    sock_ = kInvalidSocket;
    if (thread_.joinable()) thread_.join();
#ifdef _WIN32
    // Only call WSACleanup if WSAStartup was successfully called
    if (wsaInitialized_) {
        WSACleanup();
        wsaInitialized_ = false;
    }
#endif
}

Orientation OpenTrackUDP::getOrientation() const noexcept {
    // Try a bounded number of lock-free retries to avoid pathological CPU spin.
    for (int attempt = 0; attempt < 64; ++attempt) {
        uint32_t gen = orientationState_.generation.load(std::memory_order_acquire);
        if (gen & 1u) continue; // writer in progress
        float y = orientationState_.yaw.load(std::memory_order_relaxed);
        float p = orientationState_.pitch.load(std::memory_order_relaxed);
        float r = orientationState_.roll.load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (orientationState_.generation.load(std::memory_order_relaxed) == gen) {
            return {y, p, r};
        }
    }
    return {
        orientationState_.yaw.load(std::memory_order_relaxed),
        orientationState_.pitch.load(std::memory_order_relaxed),
        orientationState_.roll.load(std::memory_order_relaxed),
    };
}

// ---------------------------------------------------------------------------
// Internal thread

// OpenTrack "UDP sender" binary packet layout (48 bytes, little-endian doubles):
//   [0]  x        (cm, position — ignored for head tracking)
//   [1]  y        (cm, position — ignored for head tracking)
//   [2]  z        (cm, position — ignored for head tracking)
//   [3]  yaw      (degrees, -180…+180)
//   [4]  pitch    (degrees,  -90…+90)
//   [5]  roll     (degrees, -180…+180)
constexpr int kBinaryPacketSize = 48; // 6 * sizeof(double)

void OpenTrackUDP::listenerLoop() {
    // Buffer large enough for both the 48-byte binary packet and any text fallback.
    char buf[256];

    while (running_.load(std::memory_order_acquire)) {
        struct sockaddr_in sender{};
        socklen_t slen = sizeof(sender);

#ifdef _WIN32
        int n = ::recvfrom(static_cast<SOCKET>(sock_), buf, static_cast<int>(sizeof(buf) - 1),
                           0, reinterpret_cast<sockaddr*>(&sender), &slen);
#else
        ssize_t n = ::recvfrom(sock_, buf, sizeof(buf) - 1, 0,
                               reinterpret_cast<sockaddr*>(&sender), &slen);
#endif
        if (n <= 0) continue; // timeout or error — loop and check running_

        float y = 0.0f, p = 0.0f, rl = 0.0f;

        if (n == kBinaryPacketSize) {
            // Standard OpenTrack UDP binary protocol: 6 doubles, extract yaw/pitch/roll.
            double vals[6];
            std::memcpy(vals, buf, sizeof(vals));
            y  = static_cast<float>(vals[3]); // yaw
            p  = static_cast<float>(vals[4]); // pitch
            rl = static_cast<float>(vals[5]); // roll
        } else {
            // Fallback: text "yaw,pitch,roll\n" (used by some other tools).
            buf[n] = '\0';
            if (std::sscanf(buf, "%f,%f,%f", &y, &p, &rl) != 3) {
                continue; // unrecognised format
            }
        }

        if (!isValidOrientation(y, p, rl)) {
            continue; // discard out-of-range or NaN/Inf values
        }

        // Seqlock-style atomic write: odd generation = write in progress.
        (void)orientationState_.generation.fetch_add(1u, std::memory_order_relaxed);

        orientationState_.yaw.store(y,  std::memory_order_relaxed);
        orientationState_.pitch.store(p, std::memory_order_relaxed);
        orientationState_.roll.store(rl, std::memory_order_relaxed);

        std::atomic_thread_fence(std::memory_order_release);
        orientationState_.generation.fetch_add(1u, std::memory_order_release);
    }
}

} // namespace sht
