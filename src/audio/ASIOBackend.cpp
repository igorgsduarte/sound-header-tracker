#include "audio/ASIOBackend.h"
#include "util/Logger.h"

#include <cstring>
#include <cstdio>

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
#ifndef SHT_HAS_ASIO
    std::fprintf(stderr, "[ASIOBackend] Built without ASIO SDK — ASIO unavailable\n");
    return false;
#else
    if (s_instance && s_instance != this) {
        std::fprintf(stderr, "[ASIOBackend] Another ASIO instance is already active\n");
        return false;
    }

    // ── Locate the driver in the registry ────────────────────────────────────
    ASIOContext ctx;
    ctx.enumerate();
    const ASIODriverEntry* entry = ctx.findByName(cfg.driverName);
    if (!entry) {
        std::fprintf(stderr, "[ASIOBackend] ASIO driver not found: '%s'\n",
                     cfg.driverName.c_str());
        std::fprintf(stderr, "[ASIOBackend] Available: %s\n",
                     ctx.driverListSummary().c_str());
        return false;
    }

    // ── Instantiate the COM object ────────────────────────────────────────────
    CLSID clsid{};
    {
        std::wstring wclsid(entry->clsid.begin(), entry->clsid.end());
        if (FAILED(CLSIDFromString(wclsid.c_str(), &clsid))) {
            std::fprintf(stderr, "[ASIOBackend] Invalid CLSID: %s\n", entry->clsid.c_str());
            return false;
        }
    }

    IASIO* drv = nullptr;
    HRESULT hr = CoCreateInstance(clsid, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_IASIO, reinterpret_cast<void**>(&drv));
    if (FAILED(hr) || !drv) {
        std::fprintf(stderr, "[ASIOBackend] CoCreateInstance('%s') failed: 0x%08X\n",
                     cfg.driverName.c_str(), static_cast<unsigned>(hr));
        return false;
    }

    // ── Init driver (pass HWND of current process desktop window or nullptr) ──
    HWND hwnd = GetDesktopWindow();
    if (!drv->init(hwnd)) {
        char errMsg[128] = {};
        drv->getErrorMessage(errMsg);
        std::fprintf(stderr, "[ASIOBackend] Driver init failed: %s\n", errMsg);
        drv->Release();
        return false;
    }

    char driverName[64] = {};
    drv->getDriverName(driverName);
    SHT_LOG_INFO("ASIOBackend", std::string("Driver: ") + driverName +
                 " v" + std::to_string(drv->getDriverVersion()));

    // ── Sample rate ───────────────────────────────────────────────────────────
    if (drv->canSampleRate(cfg.sampleRate) != ASE_OK) {
        std::fprintf(stderr, "[ASIOBackend] Driver does not support %.0f Hz\n", cfg.sampleRate);
        drv->Release(); return false;
    }
    if (drv->setSampleRate(cfg.sampleRate) != ASE_OK) {
        std::fprintf(stderr, "[ASIOBackend] setSampleRate(%.0f) failed\n", cfg.sampleRate);
        drv->Release(); return false;
    }

    // ── Channel count ─────────────────────────────────────────────────────────
    long numIn = 0, numOut = 0;
    if (drv->getChannels(&numIn, &numOut) != ASE_OK) {
        std::fprintf(stderr, "[ASIOBackend] getChannels failed\n");
        drv->Release(); return false;
    }
    SHT_LOG_INFO("ASIOBackend", "Channels: " + std::to_string(numIn) +
                 " in, " + std::to_string(numOut) + " out");

    const int useInputs  = (numIn  > 0) ? (std::min)(static_cast<long>(cfg.inputChannels),  numIn)  : 0;
    const int useOutputs = (numOut > 0) ? (std::min)(static_cast<long>(cfg.outputChannels), numOut) : 0;

    if (useOutputs < 2) {
        std::fprintf(stderr,
                     "[ASIOBackend] Driver exposes %ld output channels — need at least 2\n",
                     numOut);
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
        std::fprintf(stderr, "[ASIOBackend] createBuffers failed: %ld\n", err);
        drv->Release();
        s_instance = nullptr;
        return false;
    }

    driver_           = drv;
    numInputChannels_  = useInputs;
    numOutputChannels_ = useOutputs;
    inputChannels_     = cfg.inputChannels;
    sampleRate_        = cfg.sampleRate;

    (void)outputBufStart; // used implicitly via bufferInfos_ layout

    SHT_LOG_INFO("ASIOBackend",
        "Opened  driver='" + cfg.driverName + "'"
        "  sr=" + std::to_string(static_cast<int>(cfg.sampleRate)) +
        "  buf=" + std::to_string(negotiatedBufferSize_));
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
        std::fprintf(stderr, "[ASIOBackend] start() failed: %ld\n", err);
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
                    // Detect sample type — default to float32
                    // (FlexASIO defaults to ASIOSTFloat32LSB)
                    sample = reinterpret_cast<const float*>(buf)[f];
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
        ambisonics_.process(expandedInput_, frames, orientation, bformat_);
        renderer_.process(bformat_, frames, outLeft_, outRight_);
    }

    // ── Write output to ASIO output buffers ───────────────────────────────────
#ifdef SHT_HAS_ASIO
    for (int i = 0; i < numInputChannels_ + numOutputChannels_; ++i) {
        if (bufferInfos_[i].isInput != ASIOFalse) continue;
        const int ch  = bufferInfos_[i].channelNum;
        void*     buf = bufferInfos_[i].buffers[bufferIndex];
        if (!buf) continue;
        auto* dst = reinterpret_cast<float*>(buf);
        if (ch == 0) std::memcpy(dst, outLeft_,  frames * sizeof(float));
        if (ch == 1) std::memcpy(dst, outRight_, frames * sizeof(float));
    }
#else
    (void)bufferIndex;
#endif

    lastCallbackMs_.store(callbackTimer_.elapsedMs(), std::memory_order_relaxed);
}

} // namespace sht
