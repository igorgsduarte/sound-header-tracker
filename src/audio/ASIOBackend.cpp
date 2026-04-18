#include "audio/ASIOBackend.h"
#include "util/Logger.h"

#include <cstring>
#include <cstdio>
#include <sstream>
#include <array>
#include <algorithm>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#endif

#ifdef SHT_HAS_ASIO
#include "asio_iface.h"
using namespace sht::asio_iface;
#endif

namespace sht {

namespace {

std::string hrHex(HRESULT hr) {
    std::ostringstream oss;
    oss << "0x" << std::hex << std::uppercase << static_cast<unsigned>(hr);
    return oss.str();
}

#ifdef SHT_HAS_ASIO
constexpr GUID kIIDIASIOLegacy = {
    0x47D6D9D4, 0xE949, 0x11D1, {0x86, 0xBA, 0x00, 0x60, 0x08, 0xCA, 0xAA, 0x53}
};

bool tryQueryIASIO(IUnknown* unk, const CLSID& clsid, IASIO*& outDriver, std::string& outIidLabel,
                   HRESULT& outHr) {
    outDriver = nullptr;
    outIidLabel.clear();
    outHr = E_NOINTERFACE;

    struct Candidate {
        const GUID* iid;
        const char* label;
    };

    const Candidate candidates[] = {
        {&IID_IASIO, "IID_IASIO(8D538BD5...)"},
        {&kIIDIASIOLegacy, "IID_IASIO(47D6D9D4...)"},
        {&clsid, "CLSID-as-IID"},
    };

    for (const auto& c : candidates) {
        void* ptr = nullptr;
        const HRESULT hr = unk->QueryInterface(*c.iid, &ptr);
        if (SUCCEEDED(hr) && ptr) {
            outDriver = static_cast<IASIO*>(ptr);
            outIidLabel = c.label;
            outHr = hr;
            return true;
        }
        outHr = hr;
    }

    return false;
}

float readAsioSample(const void* buffer, ASIOSampleType type, int frame) noexcept {
    switch (type) {
        case ASIOSTFloat32LSB:
            return reinterpret_cast<const float*>(buffer)[frame];
        case ASIOSTFloat64LSB:
            return static_cast<float>(reinterpret_cast<const double*>(buffer)[frame]);
        case ASIOSTInt32LSB:
            return static_cast<float>(reinterpret_cast<const int32_t*>(buffer)[frame]) *
                   (1.0f / 2147483648.0f);
        case ASIOSTInt16LSB:
            return static_cast<float>(reinterpret_cast<const int16_t*>(buffer)[frame]) *
                   (1.0f / 32768.0f);
        case ASIOSTInt24LSB: {
            const auto* p = reinterpret_cast<const uint8_t*>(buffer) + frame * 3;
            int32_t v = static_cast<int32_t>(p[0]) |
                        (static_cast<int32_t>(p[1]) << 8) |
                        (static_cast<int32_t>(p[2]) << 16);
            if (v & 0x00800000) v |= ~0x00FFFFFF;
            return static_cast<float>(v) * (1.0f / 8388608.0f);
        }
        case ASIOSTInt32LSB16:
            return static_cast<float>(reinterpret_cast<const int32_t*>(buffer)[frame] & 0xFFFF) *
                   (1.0f / 32768.0f);
        case ASIOSTInt32LSB18:
            return static_cast<float>(reinterpret_cast<const int32_t*>(buffer)[frame] & 0x3FFFF) *
                   (1.0f / 131072.0f);
        case ASIOSTInt32LSB20:
            return static_cast<float>(reinterpret_cast<const int32_t*>(buffer)[frame] & 0xFFFFF) *
                   (1.0f / 524288.0f);
        case ASIOSTInt32LSB24:
            return static_cast<float>(reinterpret_cast<const int32_t*>(buffer)[frame] & 0xFFFFFF) *
                   (1.0f / 8388608.0f);
        default:
            return 0.0f;
    }
}

void writeAsioSample(void* buffer, ASIOSampleType type, int frame, float sample) noexcept {
    const float v = std::clamp(sample, -1.0f, 1.0f);
    switch (type) {
        case ASIOSTFloat32LSB:
            reinterpret_cast<float*>(buffer)[frame] = v;
            return;
        case ASIOSTFloat64LSB:
            reinterpret_cast<double*>(buffer)[frame] = static_cast<double>(v);
            return;
        case ASIOSTInt32LSB:
            reinterpret_cast<int32_t*>(buffer)[frame] = static_cast<int32_t>(v * 2147483647.0f);
            return;
        case ASIOSTInt16LSB:
            reinterpret_cast<int16_t*>(buffer)[frame] = static_cast<int16_t>(v * 32767.0f);
            return;
        case ASIOSTInt24LSB: {
            const int32_t i24 = static_cast<int32_t>(v * 8388607.0f);
            auto* p = reinterpret_cast<uint8_t*>(buffer) + frame * 3;
            p[0] = static_cast<uint8_t>(i24 & 0xFF);
            p[1] = static_cast<uint8_t>((i24 >> 8) & 0xFF);
            p[2] = static_cast<uint8_t>((i24 >> 16) & 0xFF);
            return;
        }
        case ASIOSTInt32LSB16:
            reinterpret_cast<int32_t*>(buffer)[frame] = static_cast<int32_t>(v * 32767.0f) & 0xFFFF;
            return;
        case ASIOSTInt32LSB18:
            reinterpret_cast<int32_t*>(buffer)[frame] = static_cast<int32_t>(v * 131071.0f) & 0x3FFFF;
            return;
        case ASIOSTInt32LSB20:
            reinterpret_cast<int32_t*>(buffer)[frame] = static_cast<int32_t>(v * 524287.0f) & 0xFFFFF;
            return;
        case ASIOSTInt32LSB24:
            reinterpret_cast<int32_t*>(buffer)[frame] = static_cast<int32_t>(v * 8388607.0f) & 0xFFFFFF;
            return;
        default:
            return;
    }
}

const char* asioSampleTypeName(ASIOSampleType type) noexcept {
    switch (type) {
        case ASIOSTFloat32LSB: return "Float32LSB";
        case ASIOSTFloat64LSB: return "Float64LSB";
        case ASIOSTInt16LSB: return "Int16LSB";
        case ASIOSTInt24LSB: return "Int24LSB";
        case ASIOSTInt32LSB: return "Int32LSB";
        case ASIOSTInt32LSB16: return "Int32LSB16";
        case ASIOSTInt32LSB18: return "Int32LSB18";
        case ASIOSTInt32LSB20: return "Int32LSB20";
        case ASIOSTInt32LSB24: return "Int32LSB24";
        default: return "Unknown";
    }
}
#endif

} // namespace

// Global instance pointer required by ASIO static callbacks.
ASIOBackend* ASIOBackend::s_instance = nullptr;

// ─────────────────────────────────────────────────────────────────────────────
ASIOBackend::~ASIOBackend() {
    close();
}

void ASIOBackend::setHRTF(const HRTFLoader& loader) {
    renderer_.setHRTF(loader);
}

// ─────────────────────────────────────────────────────────────────────────────
// open()
// ─────────────────────────────────────────────────────────────────────────────
bool ASIOBackend::open(const ASIOStreamConfig& cfg) {
    lastError_.clear();
    brtStatus_ = {};
    brtStatus_.available = brtContext_.isAvailable();
    surround71Mode_ = cfg.surround71Mode;
    inputChannels_  = cfg.inputChannels;
    sampleRate_     = cfg.sampleRate;
    lossTimeoutSamples_ =
        static_cast<uint64_t>(cfg.lossTimeoutMs * cfg.sampleRate / 1000.0);
    returnToNeutralSamples_ =
        static_cast<uint64_t>(cfg.returnToNeutralMs * cfg.sampleRate / 1000.0);
    lastSeenGeneration_ = 0;
    staleSamples_       = 0;
    smoothOrientation_  = {};

#ifndef SHT_HAS_ASIO
    SHT_LOG_WARN("ASIOBackend", "Built without ASIO SDK — ASIO unavailable");
    lastError_ = "ASIO SDK headers not available at build time (SHT_HAS_ASIO disabled).";
    if (surround71Mode_) {
        brtStatus_.usingFallback = true;
        brtStatus_.lastError =
            "ASIO backend unavailable (build sem ASIO SDK). Renderização espacial desativada.";
    }
    return false;
#else
    if (s_instance && s_instance != this) {
        SHT_LOG_ERROR("ASIOBackend", "Another ASIO instance is already active");
        lastError_ = "Another ASIO instance is already active.";
        return false;
    }

    // ── Locate the driver in the registry ────────────────────────────────────
    ASIOContext ctx;
    ctx.enumerate();
    const ASIODriverEntry* entry = ctx.findByName(cfg.driverName);
    if (!entry) {
        SHT_LOG_ERROR("ASIOBackend", "ASIO driver not found: '" + cfg.driverName + "'");
        SHT_LOG_INFO("ASIOBackend", "Available ASIO drivers: " + ctx.driverListSummary());
        lastError_ = "ASIO driver not found: '" + cfg.driverName + "'.";
        return false;
    }

    // ── Instantiate the COM object ────────────────────────────────────────────
    CLSID clsid{};
    {
        std::wstring wclsid(entry->clsid.begin(), entry->clsid.end());
        if (FAILED(CLSIDFromString(wclsid.c_str(), &clsid))) {
            SHT_LOG_ERROR("ASIOBackend",
                "Invalid CLSID for driver '" + cfg.driverName + "': " + entry->clsid);
            lastError_ = "Invalid ASIO CLSID for '" + cfg.driverName + "': " + entry->clsid + ".";
            return false;
        }
    }

    // Instantiate as IUnknown first, then probe common IASIO IIDs.
    IUnknown* unk = nullptr;
    HRESULT hr = CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_IUnknown, reinterpret_cast<void**>(&unk));
    if (FAILED(hr) || !unk) {
        lastError_ = "CoCreateInstance(IUnknown) failed for '" + cfg.driverName +
                     "': " + hrHex(hr) + ".";
        SHT_LOG_ERROR("ASIOBackend", lastError_);
        return false;
    }

    IASIO* drv = nullptr;
    HRESULT qHr = E_NOINTERFACE;
    std::string iidUsed;
    if (!tryQueryIASIO(unk, clsid, drv, iidUsed, qHr) || !drv) {
        lastError_ =
            "ASIO QueryInterface failed for '" + cfg.driverName + "' (last HR=" + hrHex(qHr) +
            "). Tried IID_IASIO variants and CLSID-as-IID.";
        SHT_LOG_ERROR("ASIOBackend", lastError_);
        unk->Release();
        return false;
    }
    unk->Release();
    SHT_LOG_INFO("ASIOBackend", "ASIO COM interface acquired via " + iidUsed);

    // ── Init driver (pass HWND of current process desktop window or nullptr) ──
    HWND hwnd = GetDesktopWindow();
    if (!drv->init(hwnd)) {
        char errMsg[128] = {};
        drv->getErrorMessage(errMsg);
        SHT_LOG_ERROR("ASIOBackend", std::string("Driver init failed: ") + errMsg);
        lastError_ = "ASIO driver init failed: " + std::string(errMsg);
        drv->Release();
        return false;
    }

    char driverName[64] = {};
    drv->getDriverName(driverName);
    SHT_LOG_INFO("ASIOBackend", std::string("Driver: ") + driverName +
                 " v" + std::to_string(drv->getDriverVersion()));

    // ── Sample rate ───────────────────────────────────────────────────────────
    if (drv->canSampleRate(cfg.sampleRate) != ASE_OK) {
        SHT_LOG_ERROR("ASIOBackend",
            "Driver does not support " + std::to_string(static_cast<int>(cfg.sampleRate)) + " Hz");
        lastError_ = "ASIO driver does not support sample rate " +
                     std::to_string(static_cast<int>(cfg.sampleRate)) + " Hz.";
        drv->Release(); return false;
    }
    if (drv->setSampleRate(cfg.sampleRate) != ASE_OK) {
        SHT_LOG_ERROR("ASIOBackend",
            "setSampleRate(" + std::to_string(static_cast<int>(cfg.sampleRate)) + ") failed");
        lastError_ = "ASIO setSampleRate failed (" +
                     std::to_string(static_cast<int>(cfg.sampleRate)) + " Hz).";
        drv->Release(); return false;
    }

    // ── Channel count ─────────────────────────────────────────────────────────
    long numIn = 0, numOut = 0;
    if (drv->getChannels(&numIn, &numOut) != ASE_OK) {
        SHT_LOG_ERROR("ASIOBackend", "getChannels failed");
        lastError_ = "ASIO getChannels failed.";
        drv->Release(); return false;
    }
    SHT_LOG_INFO("ASIOBackend", "Channels: " + std::to_string(numIn) +
                 " in, " + std::to_string(numOut) + " out");

    const int useInputs  = (numIn  > 0) ? (std::min)(static_cast<long>(cfg.inputChannels),  numIn)  : 0;
    const int useOutputs = (numOut > 0) ? (std::min)(static_cast<long>(cfg.outputChannels), numOut) : 0;

    if (cfg.loopbackInput && useInputs < 1) {
        lastError_ =
            "ASIO driver opened with zero input channels. "
            "Verifique o FlexASIO.toml ([input].device=\"<Output> [Loopback]\") "
            "e o endpoint de saída.";
        SHT_LOG_ERROR("ASIOBackend", lastError_);
        drv->Release();
        return false;
    }

    if (useOutputs < 2) {
        SHT_LOG_ERROR("ASIOBackend",
            "Driver exposes " + std::to_string(numOut) + " output channels — need at least 2");
        lastError_ = "ASIO driver exposes fewer than 2 output channels.";
        drv->Release(); return false;
    }

    // ── Buffer size negotiation ───────────────────────────────────────────────
    long minBuf = 0, maxBuf = 0, preferBuf = 0, granularity = 0;
    drv->getBufferSize(&minBuf, &maxBuf, &preferBuf, &granularity);

    // Clamp requested buffer size to [min, max].
    long requested = static_cast<long>(cfg.bufferSize);
    if (requested < minBuf) requested = minBuf;
    if (requested > maxBuf) requested = maxBuf;
    if (granularity > 0 && requested % granularity != 0)
        requested = (requested / granularity) * granularity;
    if (requested < minBuf) requested = minBuf;
    if (static_cast<std::size_t>(requested) > kMaxBlockSize)
        requested = static_cast<long>(kMaxBlockSize);

    negotiatedBufferSize_ = static_cast<int>(requested);
    SHT_LOG_INFO("ASIOBackend",
        "Buffer: requested=" + std::to_string(cfg.bufferSize) +
        " negotiated=" + std::to_string(negotiatedBufferSize_) +
        " (driver min=" + std::to_string(minBuf) +
        " max=" + std::to_string(maxBuf) + " prefer=" + std::to_string(preferBuf) + ")");

    // ── Build buffer info array ───────────────────────────────────────────────
    int numBufs = 0;
    for (int i = 0; i < useInputs && numBufs < kMaxASIOChannels; ++i, ++numBufs) {
        bufferInfos_[numBufs].isInput    = ASIOTrue;
        bufferInfos_[numBufs].channelNum = i;
        bufferInfos_[numBufs].buffers[0] = nullptr;
        bufferInfos_[numBufs].buffers[1] = nullptr;
    }
    const int outputBufStart = numBufs;
    for (int i = 0; i < useOutputs && numBufs < kMaxASIOChannels; ++i, ++numBufs) {
        bufferInfos_[numBufs].isInput    = ASIOFalse;
        bufferInfos_[numBufs].channelNum = i;
        bufferInfos_[numBufs].buffers[0] = nullptr;
        bufferInfos_[numBufs].buffers[1] = nullptr;
    }

    // ── Register callbacks ────────────────────────────────────────────────────
    s_instance = this;

    callbacks_.bufferSwitch         = staticBufferSwitch;
    callbacks_.sampleRateDidChange  = staticSampleRateDidChange;
    callbacks_.asioMessage          = staticAsioMessage;
    callbacks_.bufferSwitchTimeInfo = nullptr; // not used

    ASIOError err = drv->createBuffers(bufferInfos_, numBufs, requested, &callbacks_);
    if (err != ASE_OK && err != ASE_SUCCESS) {
        SHT_LOG_ERROR("ASIOBackend", "createBuffers failed: " + std::to_string(static_cast<long>(err)));
        lastError_ = "ASIO createBuffers failed: " + std::to_string(static_cast<long>(err)) + ".";
        drv->Release();
        s_instance = nullptr;
        return false;
    }

    for (int i = 0; i < numBufs; ++i) {
        channelInfos_[i] = {};
        channelInfos_[i].channel = bufferInfos_[i].channelNum;
        channelInfos_[i].isInput = bufferInfos_[i].isInput;
        channelInfos_[i].isActive = ASIOTrue;
        if (drv->getChannelInfo(&channelInfos_[i]) != ASE_OK) {
            channelInfos_[i].type = ASIOSTFloat32LSB;
            SHT_LOG_WARN("ASIOBackend",
                         "getChannelInfo failed for channel " + std::to_string(i) +
                             " — assuming float32");
        }
        SHT_LOG_INFO("ASIOBackend",
                     std::string("Channel[") + std::to_string(i) + "] " +
                         (bufferInfos_[i].isInput == ASIOTrue ? "IN " : "OUT ") +
                         "ch=" + std::to_string(bufferInfos_[i].channelNum) +
                         " type=" + asioSampleTypeName(channelInfos_[i].type));
    }

    driver_           = drv;
    numInputChannels_  = useInputs;
    numOutputChannels_ = useOutputs;

    (void)outputBufStart; // used implicitly via bufferInfos_ layout

    // ── BRT runtime setup (games/surround mode only) ─────────────────────────
    if (surround71Mode_) {
        if (brtContext_.isAvailable()) {
            if (brtContext_.initialize(cfg.sampleRate, negotiatedBufferSize_)) {
                brtStatus_.active = true;
                brtContext_.setNearField(cfg.nearFieldEnabled);
                brtContext_.setITDEnabled(cfg.itdEnabled);
                brtContext_.setInterpolationEnabled(cfg.hrtfInterpolationEnabled);
                if (!cfg.hrtfPath.empty() && !brtContext_.loadSOFA(cfg.hrtfPath)) {
                    brtStatus_.lastError = brtContext_.lastError();
                    if (!brtStatus_.lastError.empty()) {
                        SHT_LOG_WARN("ASIOBackend",
                                     brtStatus_.lastError + " Using BRT fallback HRTF.");
                    }
                }
                constexpr float kPi = 3.14159265358979f;
                brtContext_.setHeadRadius(cfg.headCircumferenceCm / (200.0f * kPi));
                brtStatus_.sofaLoaded    = brtContext_.isHRTFLoaded();
                brtStatus_.usingFallback = brtContext_.isUsingFallback();
            } else {
                brtStatus_.usingFallback = true;
                brtStatus_.lastError     = brtContext_.lastError();
                if (brtStatus_.lastError.empty()) {
                    brtStatus_.lastError =
                        "BRT initialization failed on ASIO backend. Using legacy binaural path.";
                }
                SHT_LOG_WARN("ASIOBackend", brtStatus_.lastError);
            }
        } else {
            brtStatus_.usingFallback = true;
            brtStatus_.lastError =
                "BRT unavailable in this build. ASIO is using legacy ambisonics renderer.";
            SHT_LOG_WARN("ASIOBackend", brtStatus_.lastError);
        }
    }

    SHT_LOG_INFO("ASIOBackend",
        "Opened  driver='" + cfg.driverName + "'"
        "  sr=" + std::to_string(static_cast<int>(cfg.sampleRate)) +
        "  buf=" + std::to_string(negotiatedBufferSize_) +
        "  renderer=" + ((surround71Mode_ && brtStatus_.active) ? "brt" : "legacy"));
    return true;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
bool ASIOBackend::start() {
#ifndef SHT_HAS_ASIO
    return false;
#else
    if (!driver_) return false;

    dropoutCount_.store(0, std::memory_order_relaxed);
    ringWriteFrame_ = 0;
    ringReadFrame_  = 0;

    const auto err = driver_->start();
    if (err != ASE_OK && err != ASE_SUCCESS) {
        SHT_LOG_ERROR("ASIOBackend", "start() failed: " + std::to_string(static_cast<long>(err)));
        lastError_ = "ASIO start() failed: " + std::to_string(static_cast<long>(err)) + ".";
        return false;
    }
    running_.store(true, std::memory_order_release);
    SHT_LOG_INFO("ASIOBackend", "Stream started");
    return true;
#endif
}

void ASIOBackend::stop() {
#ifdef SHT_HAS_ASIO
    if (!running_.exchange(false, std::memory_order_release)) return;
    if (driver_) driver_->stop();
    SHT_LOG_INFO("ASIOBackend", "Stream stopped");
#endif
}

void ASIOBackend::close() {
#ifdef SHT_HAS_ASIO
    stop();
    if (driver_) {
        driver_->disposeBuffers();
        driver_->Release();
        driver_ = nullptr;
    }
    if (s_instance == this) s_instance = nullptr;
    numInputChannels_  = 0;
    numOutputChannels_ = 0;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────
// Static callbacks
// ─────────────────────────────────────────────────────────────────────────────
void ASIOBackend::staticBufferSwitch(long bufferIndex, asio_iface::ASIOBool /*directProcess*/) {
    if (s_instance) s_instance->onBufferSwitch(bufferIndex);
}

void ASIOBackend::staticSampleRateDidChange(double /*sRate*/) {
    // SHT does not support runtime sample-rate changes.
}

long ASIOBackend::staticAsioMessage(long selector, long /*value*/,
                                     void* /*message*/, double* /*opt*/) {
    switch (selector) {
        case 2:  return 2;    // kAsioEngineVersion: we support v2
        case 7:  return 1;    // kAsioSupportsTimeInfo: yes
        case 3:  return 1;    // kAsioResetRequest: acknowledge
        default: return 0;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Hot path — called by the ASIO driver thread at hardware rate.
// NO heap allocation. NO mutex. NO blocking I/O.
// ─────────────────────────────────────────────────────────────────────────────
void ASIOBackend::onBufferSwitch(long bufferIndex) {
    if (!running_.load(std::memory_order_acquire)) return;

    drainInputBuffers(bufferIndex);
    processBlock(bufferIndex, static_cast<std::size_t>(negotiatedBufferSize_));

#ifdef SHT_HAS_ASIO
    if (driver_) driver_->outputReady(); // notify driver output is filled
#endif
}

void ASIOBackend::drainInputBuffers(long bufferIndex) {
#ifdef SHT_HAS_ASIO
    const int frames = negotiatedBufferSize_;
    for (int f = 0; f < frames; ++f) {
        const std::size_t wi = (ringWriteFrame_ % kRingFrames) * kSurroundCh;
        for (int c = 0; c < static_cast<int>(kSurroundCh); ++c) {
            float sample = 0.0f;
            if (c < numInputChannels_) {
                // Each bufferInfo for input ch c is at index c in the array.
                const void* buf = bufferInfos_[c].buffers[bufferIndex];
                if (buf) {
                    const ASIOSampleType type = channelInfos_[c].type;
                    sample = readAsioSample(buf, type, f);
                }
            }
            captureRing_[wi + c] = sample;
        }
        ++ringWriteFrame_;
    }
#else
    (void)bufferIndex;
#endif
}

void ASIOBackend::processBlock(long bufferIndex, std::size_t frames) {
    callbackTimer_.reset();

    if (frames == 0 || frames > kMaxBlockSize) return;

    // ── Read orientation (lock-free) ──────────────────────────────────────────
    Orientation orientation;
    if (tracker_) {
        const uint32_t gen = tracker_->lastPacketGeneration();
        if (gen != lastSeenGeneration_) {
            lastSeenGeneration_ = gen;
            staleSamples_       = 0;
            const Orientation raw = tracker_->getOrientation();
            const float alpha = smoothingFactor_.load(std::memory_order_relaxed);
            if (alpha < 0.001f) {
                smoothOrientation_ = raw;
            } else {
                smoothOrientation_.yaw   = raw.yaw   * (1.0f - alpha) + smoothOrientation_.yaw   * alpha;
                smoothOrientation_.pitch = raw.pitch * (1.0f - alpha) + smoothOrientation_.pitch * alpha;
                smoothOrientation_.roll  = raw.roll  * (1.0f - alpha) + smoothOrientation_.roll  * alpha;
            }
        } else {
            staleSamples_ += frames;
            if (staleSamples_ > lossTimeoutSamples_ && returnToNeutralSamples_ > 0) {
                const uint64_t decay = staleSamples_ - lossTimeoutSamples_;
                const float alpha = static_cast<float>(decay) /
                                    static_cast<float>(returnToNeutralSamples_);
                const float t = 1.0f - (alpha < 1.0f ? alpha : 1.0f);
                smoothOrientation_.yaw   *= t;
                smoothOrientation_.pitch *= t;
                smoothOrientation_.roll  *= t;
            }
        }
        orientation = smoothOrientation_;
    }

    // ── Build expanded 8ch input from ring ───────────────────────────────────
    const std::size_t available = ringWriteFrame_ - ringReadFrame_;
    if (available < frames) {
        dropoutCount_.fetch_add(1, std::memory_order_relaxed);
        std::memset(expandedInput_, 0, frames * kSurroundCh * sizeof(float));
    } else {
        for (std::size_t f = 0; f < frames; ++f) {
            const std::size_t ri = (ringReadFrame_ % kRingFrames) * kSurroundCh;
            for (std::size_t c = 0; c < kSurroundCh; ++c)
                expandedInput_[f * kSurroundCh + c] = captureRing_[ri + c];
            ++ringReadFrame_;
        }
    }

    if (bypass_.load(std::memory_order_acquire)) {
        // Bypass: copy FL/FR to output buffers unprocessed.
#ifdef SHT_HAS_ASIO
        for (std::size_t f = 0; f < frames; ++f) {
            outLeft_[f]  = expandedInput_[f * kSurroundCh + 0];
            outRight_[f] = expandedInput_[f * kSurroundCh + 1];
        }
#endif
    } else {
        // Full DSP chain
        if (surround71Mode_ && brtStatus_.active) {
            brtContext_.updateListenerOrientation(orientation.yaw, orientation.pitch,
                                                  orientation.roll);
            brtContext_.process(expandedInput_, outLeft_, outRight_, frames);
        } else {
            ambisonics_.process(expandedInput_, frames, orientation, bformat_);
            renderer_.process(bformat_, frames, outLeft_, outRight_);
        }
    }

    // ── Write output to ASIO output buffers ───────────────────────────────────
#ifdef SHT_HAS_ASIO
    for (int i = 0; i < numInputChannels_ + numOutputChannels_; ++i) {
        if (bufferInfos_[i].isInput != ASIOFalse) continue;
        const int ch  = bufferInfos_[i].channelNum;
        void*     buf = bufferInfos_[i].buffers[bufferIndex];
        if (!buf) continue;
        const ASIOSampleType type = channelInfos_[i].type;
        for (std::size_t f = 0; f < frames; ++f) {
            float v = 0.0f;
            if (ch == 0) v = outLeft_[f];
            if (ch == 1) v = outRight_[f];
            writeAsioSample(buf, type, static_cast<int>(f), v);
        }
    }
#else
    (void)bufferIndex;
#endif

    lastCallbackMs_.store(callbackTimer_.elapsedMs(), std::memory_order_relaxed);
}

} // namespace sht
