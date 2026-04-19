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

enum class PosePacketLayout {
    XYZ_YPR, // [x,y,z,yaw,pitch,roll]
    YPR_XYZ, // [yaw,pitch,roll,x,y,z]
};

[[nodiscard]] float norm3(double a, double b, double c) noexcept {
    return static_cast<float>(std::sqrt(a * a + b * b + c * c));
}

[[nodiscard]] float maxAbs3(double a, double b, double c) noexcept {
    const float aa = static_cast<float>(std::abs(a));
    const float bb = static_cast<float>(std::abs(b));
    const float cc = static_cast<float>(std::abs(c));
    return (aa > bb) ? ((aa > cc) ? aa : cc) : ((bb > cc) ? bb : cc);
}

// OpenTrack deployments in the wild can use either [x,y,z,y,p,r] or [y,p,r,x,y,z].
// Keep XYZ_YPR as default, but switch when one triplet is clearly rotational
// activity while the other remains near-centred positional data.
[[nodiscard]] PosePacketLayout detectLayout(const double vals[6],
                                            PosePacketLayout current) noexcept {
    constexpr float kLikelyAngle = 20.0f;
    constexpr float kLikelyPos   = 15.0f;
    constexpr float kMinActivity = 12.0f;
    constexpr float kRatio       = 1.8f;

    const float firstMax   = maxAbs3(vals[0], vals[1], vals[2]);
    const float secondMax  = maxAbs3(vals[3], vals[4], vals[5]);
    const float firstNorm  = norm3(vals[0], vals[1], vals[2]);
    const float secondNorm = norm3(vals[3], vals[4], vals[5]);

    if (firstMax >= kLikelyAngle && secondMax <= kLikelyPos) {
        return PosePacketLayout::YPR_XYZ;
    }
    if (secondMax >= kLikelyAngle && firstMax <= kLikelyPos) {
        return PosePacketLayout::XYZ_YPR;
    }
    if (firstNorm >= kMinActivity && firstNorm > secondNorm * kRatio) {
        return PosePacketLayout::YPR_XYZ;
    }
    if (secondNorm >= kMinActivity && secondNorm > firstNorm * kRatio) {
        return PosePacketLayout::XYZ_YPR;
    }
    return current;
}

// Only reject NaN/Inf values. Range clamping is done in the DSP/UI layers
// so we don't accidentally drop valid packets from trackers that report large
// or unusual values (e.g. position in mm, yaw beyond ±180, pre-calibration spikes).
[[nodiscard]] bool isValidPacket(float yaw, float pitch, float roll,
                                  float x, float y, float z) noexcept {
    return std::isfinite(yaw) && std::isfinite(pitch) && std::isfinite(roll)
        && std::isfinite(x)   && std::isfinite(y)     && std::isfinite(z);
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
    for (int attempt = 0; attempt < 64; ++attempt) {
        uint32_t gen = orientationState_.generation.load(std::memory_order_acquire);
        if (gen & 1u) continue; // writer in progress
        float y = orientationState_.yaw.load(std::memory_order_relaxed);
        float p = orientationState_.pitch.load(std::memory_order_relaxed);
        float r = orientationState_.roll.load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (orientationState_.generation.load(std::memory_order_relaxed) == gen) {
            return {y - yawOffset_.load(std::memory_order_acquire),
                    p - pitchOffset_.load(std::memory_order_acquire),
                    r - rollOffset_.load(std::memory_order_acquire)};
        }
    }
    return {
        orientationState_.yaw.load(std::memory_order_relaxed)   - yawOffset_.load(std::memory_order_acquire),
        orientationState_.pitch.load(std::memory_order_relaxed) - pitchOffset_.load(std::memory_order_acquire),
        orientationState_.roll.load(std::memory_order_relaxed)  - rollOffset_.load(std::memory_order_acquire),
    };
}

void OpenTrackUDP::zero() noexcept {
    // Read raw orientation using the seqlock and store as offset.
    for (int attempt = 0; attempt < 64; ++attempt) {
        uint32_t gen = orientationState_.generation.load(std::memory_order_acquire);
        if (gen & 1u) continue;
        float y = orientationState_.yaw.load(std::memory_order_relaxed);
        float p = orientationState_.pitch.load(std::memory_order_relaxed);
        float r = orientationState_.roll.load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (orientationState_.generation.load(std::memory_order_relaxed) == gen) {
            yawOffset_.store(y, std::memory_order_release);
            pitchOffset_.store(p, std::memory_order_release);
            rollOffset_.store(r, std::memory_order_release);
            return;
        }
    }
    // Fallback: best-effort values even if seqlock did not quiesce.
    yawOffset_.store(orientationState_.yaw.load(std::memory_order_relaxed),
                     std::memory_order_release);
    pitchOffset_.store(orientationState_.pitch.load(std::memory_order_relaxed),
                       std::memory_order_release);
    rollOffset_.store(orientationState_.roll.load(std::memory_order_relaxed),
                      std::memory_order_release);
}

HeadPosition OpenTrackUDP::getPosition() const noexcept {
    for (int attempt = 0; attempt < 64; ++attempt) {
        uint32_t gen = orientationState_.generation.load(std::memory_order_acquire);
        if (gen & 1u) continue;
        constexpr float px = 0.0f; // temporarily disabled (user-requested)
        constexpr float py = 0.0f; // temporarily disabled (user-requested)
        float pz = orientationState_.z.load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
        if (orientationState_.generation.load(std::memory_order_relaxed) == gen) {
            return {px, py, pz};
        }
    }
    return {
        0.0f,
        0.0f,
        orientationState_.z.load(std::memory_order_relaxed),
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
    PosePacketLayout layout = PosePacketLayout::XYZ_YPR;
    double prevVals[6] = {};
    bool havePrevVals = false;
    float firstDeltaEma = 0.0f;
    float secondDeltaEma = 0.0f;

    auto updateLayout = [&](const double vals[6]) {
        if (havePrevVals) {
            const float dFirst = norm3(vals[0] - prevVals[0],
                                       vals[1] - prevVals[1],
                                       vals[2] - prevVals[2]);
            const float dSecond = norm3(vals[3] - prevVals[3],
                                        vals[4] - prevVals[4],
                                        vals[5] - prevVals[5]);
            constexpr float kEmaAlpha   = 0.15f;
            constexpr float kDeltaRatio = 1.7f;
            constexpr float kMinDelta   = 0.03f;

            firstDeltaEma = firstDeltaEma * (1.0f - kEmaAlpha) + dFirst * kEmaAlpha;
            secondDeltaEma = secondDeltaEma * (1.0f - kEmaAlpha) + dSecond * kEmaAlpha;

            if (firstDeltaEma > secondDeltaEma * kDeltaRatio && firstDeltaEma > kMinDelta) {
                layout = PosePacketLayout::YPR_XYZ;
            } else if (secondDeltaEma > firstDeltaEma * kDeltaRatio &&
                       secondDeltaEma > kMinDelta) {
                layout = PosePacketLayout::XYZ_YPR;
            }
        }

        layout = detectLayout(vals, layout);
        std::memcpy(prevVals, vals, sizeof(prevVals));
        havePrevVals = true;
    };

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
        float px = 0.0f, py = 0.0f, pz = 0.0f;

        if (n == kBinaryPacketSize) {
            // OpenTrack UDP binary protocol variants seen in practice:
            //   A) [x,y,z,yaw,pitch,roll]
            //   B) [yaw,pitch,roll,x,y,z]
            // We auto-detect and keep the current layout unless strong evidence
            // indicates the opposite ordering.
            double vals[6];
            std::memcpy(vals, buf, sizeof(vals));
            updateLayout(vals);
            if (layout == PosePacketLayout::XYZ_YPR) {
                px = static_cast<float>(vals[0]);
                py = static_cast<float>(vals[1]);
                pz = static_cast<float>(vals[2]);
                y  = static_cast<float>(vals[3]);
                p  = static_cast<float>(vals[4]);
                rl = static_cast<float>(vals[5]);
            } else {
                y  = static_cast<float>(vals[0]);
                p  = static_cast<float>(vals[1]);
                rl = static_cast<float>(vals[2]);
                px = static_cast<float>(vals[3]);
                py = static_cast<float>(vals[4]);
                pz = static_cast<float>(vals[5]);
            }
        } else {
            // Text fallback supports:
            //   "yaw,pitch,roll"
            //   "a,b,c,d,e,f" (auto-detected as XYZ_YPR or YPR_XYZ)
            buf[n] = '\0';
            float a = 0.0f, b = 0.0f, c = 0.0f, d = 0.0f, e = 0.0f, f = 0.0f;
            if (std::sscanf(buf, "%f,%f,%f,%f,%f,%f", &a, &b, &c, &d, &e, &f) == 6) {
                const double vals[6] = {a, b, c, d, e, f};
                updateLayout(vals);
                if (layout == PosePacketLayout::XYZ_YPR) {
                    px = a; py = b; pz = c;
                    y  = d; p  = e; rl = f;
                } else {
                    y  = a; p  = b; rl = c;
                    px = d; py = e; pz = f;
                }
            } else if (std::sscanf(buf, "%f,%f,%f", &y, &p, &rl) != 3) {
                continue; // unrecognised format
            }
        }

        if (!isValidPacket(y, p, rl, px, py, pz)) {
            continue; // discard out-of-range or NaN/Inf values
        }

        // Seqlock-style atomic write: odd generation = write in progress.
        (void)orientationState_.generation.fetch_add(1u, std::memory_order_relaxed);

        orientationState_.yaw.store(y,   std::memory_order_relaxed);
        orientationState_.pitch.store(p,  std::memory_order_relaxed);
        orientationState_.roll.store(rl,  std::memory_order_relaxed);
        orientationState_.x.store(px,     std::memory_order_relaxed);
        orientationState_.y.store(py,     std::memory_order_relaxed);
        orientationState_.z.store(pz,     std::memory_order_relaxed);

        std::atomic_thread_fence(std::memory_order_release);
        orientationState_.generation.fetch_add(1u, std::memory_order_release);
    }
}

} // namespace sht
