#include "audio/AudioEngine.h"
#include "util/Logger.h"
#include <cstring>
#include <cstdio>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
#include <avrt.h>
#include <objbase.h>

#ifdef _MSC_VER
#pragma comment(lib, "avrt.lib")
#endif

#ifndef AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM
#define AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM 0x80000000
#endif
#ifndef AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY
#define AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY 0x08000000
#endif

namespace sht {

namespace {

// IEEE float GUID: {00000003-0000-0010-8000-00AA00389B71}
static const GUID kSubtypeIeeeFloat = {
    0x00000003, 0x0000, 0x0010,
    {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}
};

// 7.1 surround channel mask: FL FR FC LFE BL BR SL SR
constexpr DWORD kChannelMask71 =
    SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT |
    SPEAKER_FRONT_CENTER | SPEAKER_LOW_FREQUENCY |
    SPEAKER_BACK_LEFT | SPEAKER_BACK_RIGHT |
    SPEAKER_SIDE_LEFT | SPEAKER_SIDE_RIGHT;

constexpr DWORD kChannelMaskStereo =
    SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT;

void fillFloat32Wfx(WAVEFORMATEXTENSIBLE& wfx, int ch, int rate, DWORD mask) {
    wfx = {};
    wfx.Format.wFormatTag      = WAVE_FORMAT_EXTENSIBLE;
    wfx.Format.nChannels       = static_cast<WORD>(ch);
    wfx.Format.nSamplesPerSec  = static_cast<DWORD>(rate);
    wfx.Format.wBitsPerSample  = 32;
    wfx.Format.nBlockAlign     = static_cast<WORD>(ch * 4);
    wfx.Format.nAvgBytesPerSec = static_cast<DWORD>(rate * ch * 4);
    wfx.Format.cbSize          = static_cast<WORD>(
        sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX));
    wfx.Samples.wValidBitsPerSample = 32;
    wfx.dwChannelMask = mask;
    wfx.SubFormat     = kSubtypeIeeeFloat;
}

} // namespace

AudioEngine::~AudioEngine() {
    stop();
    close();
}

void AudioEngine::setHRTF(const HRTFLoader& loader) {
    renderer_.setHRTF(loader);
    if (asioBackend_) asioBackend_->setHRTF(loader);
    hrtfLoader_ = &loader;
}

bool AudioEngine::open(const AudioConfig& cfg, const DeviceManager& dm) {
    lastError_.clear();
    brtStatus_ = {};
    brtStatus_.available = brtContext_.isAvailable();

    // ── ASIO backend dispatch ─────────────────────────────────────────────────
    if (cfg.backend == AudioBackend::ASIO) {
        if (!asioBackend_) {
            asioBackend_ = std::make_unique<ASIOBackend>();
            if (hrtfLoader_) asioBackend_->setHRTF(*hrtfLoader_);
        }
        asioBackend_->setTracker(tracker_);
        asioBackend_->setBypass(bypass_.load(std::memory_order_acquire));
        asioBackend_->setSmoothingFactor(cfg.smoothingFactor);

        ASIOStreamConfig asioCfg;
        asioCfg.driverName     = cfg.asioDriverName.empty() ? "FlexASIO" : cfg.asioDriverName;
        asioCfg.sampleRate     = cfg.sampleRate;
        asioCfg.bufferSize     = static_cast<int>(cfg.bufferSize);
        asioCfg.inputChannels  = cfg.inputChannels;
        asioCfg.outputChannels = cfg.outputChannels;
        asioCfg.loopbackInput  = true;
        asioCfg.surround71Mode = (cfg.engineMode == AudioEngineMode::Surround71Binaural);
        asioCfg.hrtfPath       = cfg.hrtfPath;
        asioCfg.nearFieldEnabled         = cfg.nearFieldEnabled;
        asioCfg.headCircumferenceCm      = cfg.headCircumferenceCm;
        asioCfg.itdEnabled               = cfg.itdEnabled;
        asioCfg.hrtfInterpolationEnabled = cfg.hrtfInterpolationEnabled;
        asioCfg.lossTimeoutMs            = cfg.lossTimeoutMs;
        asioCfg.returnToNeutralMs        = cfg.returnToNeutralMs;

        if (!asioBackend_->open(asioCfg)) {
            // ASIO was explicitly selected — do not silently fall back to WASAPI.
            // In Game mode WASAPI would always hit the feedback-loop guard
            // (no separate input device), replacing this real error with a
            // misleading "feedback loop" message.
            const std::string asioDetail = asioBackend_->lastError();
            lastError_ =
                "ASIO backend failed to open. "
                "Verifique se o FlexASIO.toml em %USERPROFILE% está correto "
                "e se o dispositivo de saída selecionado está disponível. "
                "Detalhes: " + (asioDetail.empty() ? std::string("veja o console (stderr).")
                                                   : asioDetail);
            SHT_LOG_ERROR("AudioEngine", lastError_);
            return false;
        }

        const ASIOBRTRuntimeStatus& asioBrt = asioBackend_->brtStatus();
        brtStatus_.available     = asioBrt.available;
        brtStatus_.active        = asioBrt.active;
        brtStatus_.sofaLoaded    = asioBrt.sofaLoaded;
        brtStatus_.usingFallback = asioBrt.usingFallback;
        brtStatus_.lastError     = asioBrt.lastError;
        if (!brtStatus_.lastError.empty()) {
            SHT_LOG_WARN("AudioEngine", "ASIO runtime: " + brtStatus_.lastError);
        }

        activeBackend_ = AudioBackend::ASIO;
        return true;
    }

    activeBackend_ = AudioBackend::WASAPI;
    // ── WASAPI backend ────────────────────────────────────────────────────────
    if (cfg.sampleRate <= 0.0) {
        std::fprintf(stderr, "[AudioEngine] Invalid sample rate: %.3f\n", cfg.sampleRate);
        return false;
    }
    if (cfg.bufferSize == 0 || cfg.bufferSize > kMaxBlockSize) {
        std::fprintf(stderr, "[AudioEngine] Invalid buffer size: %zu (supported 1..%zu)\n",
                     cfg.bufferSize, kMaxBlockSize);
        return false;
    }
    if (cfg.engineMode == AudioEngineMode::Surround71Binaural) {
        if (cfg.inputChannels != static_cast<int>(kSurroundChannels)) {
            std::fprintf(stderr,
                         "[AudioEngine] Surround71Binaural requires %zu input channels, got %d\n",
                         kSurroundChannels, cfg.inputChannels);
            return false;
        }
    } else if (cfg.engineMode == AudioEngineMode::StereoBinaural) {
        if (cfg.inputChannels < 1 || cfg.inputChannels > 2) {
            std::fprintf(stderr,
                         "[AudioEngine] StereoBinaural requires 1 or 2 input channels, got %d\n",
                         cfg.inputChannels);
            return false;
        }
    }
    if (cfg.outputChannels != 2) {
        std::fprintf(stderr, "[AudioEngine] Unsupported output channel count: %d (expected 2)\n",
                     cfg.outputChannels);
        return false;
    }

    // ── Resolve WASAPI device IDs via DeviceManager ───────────────────────────
    // Both Surround71Binaural (7.1 games) and StereoBinaural (music apps) can
    // capture from a user-selected input endpoint. When inputDevice is -1, the
    // engine falls back to loopback capture on the selected/default output.
    const AudioDeviceInfo* inputInfo =
        (cfg.inputDevice >= 0) ? dm.findDevice(cfg.inputDevice) : nullptr;

    const AudioDeviceInfo* outputInfo = (cfg.outputDevice >= 0)
        ? dm.findDevice(cfg.outputDevice) : nullptr;

    if (cfg.inputDevice >= 0 && !inputInfo) {
        std::fprintf(stderr, "[AudioEngine] Input device index %d not found\n",
                     cfg.inputDevice);
        return false;
    }
    if (cfg.outputDevice >= 0 && !outputInfo) {
        std::fprintf(stderr, "[AudioEngine] Output device index %d not found\n",
                     cfg.outputDevice);
        return false;
    }

    const bool inputHasWASAPIId = inputInfo &&
                                  inputInfo->backend == DeviceBackend::WASAPI &&
#ifdef _WIN32
                                  !inputInfo->wasapiId.empty();
#else
                                  true;
#endif
    if (cfg.inputDevice >= 0 && !inputHasWASAPIId) {
        std::fprintf(stderr,
                     "[AudioEngine] Input device index %d is not a valid WASAPI endpoint\n",
                     cfg.inputDevice);
        return false;
    }

    // ── Create a temporary enumerator (COM already initialised by WASAPIContext) ──
    IMMDeviceEnumerator* enumerator = nullptr;
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                  __uuidof(IMMDeviceEnumerator),
                                  reinterpret_cast<void**>(&enumerator));
    if (FAILED(hr)) {
        std::fprintf(stderr, "[AudioEngine] CoCreateInstance failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        return false;
    }

    // ── Open capture device ───────────────────────────────────────────────────
    // Determine whether the selected output is a real WASAPI render endpoint.
    // ASIO driver entries have an empty wasapiId and must never be passed to
    // GetDevice() — treat them the same as "no output selected" and use the
    // system default render endpoint.
    const bool outputHasWASAPIId = outputInfo &&
                                   outputInfo->backend == DeviceBackend::WASAPI &&
#ifdef _WIN32
                                   !outputInfo->wasapiId.empty();
#else
                                   true;
#endif

    bool captureIsRender = false;  // true when the capture device is a render endpoint (loopback)
    if (!inputInfo) {
        // WASAPI loopback on the render (output) endpoint — captures all audio
        // playing to that device automatically.  No virtual cable or per-app
        // routing is needed.
        if (outputHasWASAPIId) {
            hr = enumerator->GetDevice(outputInfo->wasapiId.c_str(), &captureDevice_);
        } else {
            hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &captureDevice_);
        }
        captureIsRender = true;
        if (FAILED(hr) || !captureDevice_) {
            std::fprintf(stderr, "[AudioEngine] Open loopback capture device failed: 0x%08X\n",
                         static_cast<unsigned>(hr));
            enumerator->Release();
            return false;
        }
        SHT_LOG_INFO("AudioEngine",
            "Capture: WASAPI loopback on output endpoint '" +
            (outputInfo ? outputInfo->name : "default") + "'");
    } else {
        hr = enumerator->GetDevice(inputInfo->wasapiId.c_str(), &captureDevice_);
        captureIsRender = inputInfo->isRenderEndpoint;
        SHT_LOG_INFO("AudioEngine",
            std::string("Capture: ") +
            (captureIsRender ? "loopback on render endpoint '" : "direct capture from '") +
            inputInfo->name + "' (idx=" + std::to_string(cfg.inputDevice) + ")");
    }
    if (FAILED(hr) || !captureDevice_) {
        std::fprintf(stderr, "[AudioEngine] Open capture device failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        enumerator->Release();
        return false;
    }

    hr = captureDevice_->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                                   reinterpret_cast<void**>(&captureClient_));
    if (FAILED(hr)) {
        std::fprintf(stderr, "[AudioEngine] Activate capture client failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        close(); enumerator->Release(); return false;
    }

    // For loopback (render endpoint): initialize with the device's native mix format.
    // AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM is unreliable with LOOPBACK on many Windows
    // builds; using GetMixFormat() guarantees Initialize() succeeds.
    constexpr REFERENCE_TIME kCaptureBuf = 2000000; // 200 ms
    int captureChActual = cfg.inputChannels; // actual channel count in the captured buffer
    if (captureIsRender) {
        WAVEFORMATEX* pMixFmt = nullptr;
        hr = captureClient_->GetMixFormat(&pMixFmt);
        if (FAILED(hr) || !pMixFmt) {
            std::fprintf(stderr, "[AudioEngine] GetMixFormat(capture) failed: 0x%08X\n",
                         static_cast<unsigned>(hr));
            close(); enumerator->Release(); return false;
        }
        captureChActual = pMixFmt->nChannels;
        std::fprintf(stderr, "[AudioEngine] Loopback mix format: %d ch @ %lu Hz fmt=%04X\n",
                     pMixFmt->nChannels, pMixFmt->nSamplesPerSec, pMixFmt->wFormatTag);
        hr = captureClient_->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                         AUDCLNT_STREAMFLAGS_LOOPBACK,
                                         kCaptureBuf, 0, pMixFmt, nullptr);
        CoTaskMemFree(pMixFmt);
    } else {
        const int captureCh = cfg.inputChannels;
        const DWORD captureMask = (captureCh >= 8) ? kChannelMask71 : kChannelMaskStereo;
        WAVEFORMATEXTENSIBLE captureWfx{};
        fillFloat32Wfx(captureWfx, captureCh, static_cast<int>(cfg.sampleRate), captureMask);
        hr = captureClient_->Initialize(
            AUDCLNT_SHAREMODE_SHARED,
            AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
            kCaptureBuf, 0,
            reinterpret_cast<WAVEFORMATEX*>(&captureWfx), nullptr);
    }
    if (FAILED(hr)) {
        std::fprintf(stderr, "[AudioEngine] Capture Initialize failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        close(); enumerator->Release(); return false;
    }

    hr = captureClient_->GetService(__uuidof(IAudioCaptureClient),
                                     reinterpret_cast<void**>(&captureReader_));
    if (FAILED(hr)) {
        std::fprintf(stderr, "[AudioEngine] GetService(IAudioCaptureClient) failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        close(); enumerator->Release(); return false;
    }

    // ── Open render device ────────────────────────────────────────────────────
    // Guard against ASIO entries that carry an empty wasapiId — fall back to
    // the system default output rather than calling GetDevice(L"").
    if (outputHasWASAPIId) {
        hr = enumerator->GetDevice(outputInfo->wasapiId.c_str(), &renderDevice_);
    } else {
        hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &renderDevice_);
    }
    SHT_LOG_INFO("AudioEngine",
        "Render: output device '" +
        (outputInfo ? outputInfo->name : "default") + "'" +
        (cfg.outputDevice >= 0 ? " (idx=" + std::to_string(cfg.outputDevice) + ")" : ""));
    enumerator->Release(); // no longer needed
    if (FAILED(hr) || !renderDevice_) {
        std::fprintf(stderr, "[AudioEngine] Open render device failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        close(); return false;
    }

    hr = renderDevice_->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr,
                                  reinterpret_cast<void**>(&renderClient_));
    if (FAILED(hr)) {
        std::fprintf(stderr, "[AudioEngine] Activate render client failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        close(); return false;
    }

    REFERENCE_TIME defaultPeriod = 0, minPeriod = 0;
    renderClient_->GetDevicePeriod(&defaultPeriod, &minPeriod);

    // Desired buffer period from cfg.bufferSize.
    const REFERENCE_TIME desiredPeriod = static_cast<REFERENCE_TIME>(
        static_cast<double>(cfg.bufferSize) / cfg.sampleRate * 10000000.0);
    const REFERENCE_TIME renderPeriod =
        (desiredPeriod > minPeriod) ? desiredPeriod : minPeriod;

    WAVEFORMATEXTENSIBLE renderWfx{};
    fillFloat32Wfx(renderWfx, 2, static_cast<int>(cfg.sampleRate), kChannelMaskStereo);

    renderEvent_ = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (!renderEvent_) {
        std::fprintf(stderr, "[AudioEngine] CreateEvent failed\n");
        close(); return false;
    }

    // Exclusive render is incompatible with WASAPI loopback capture on the same
    // endpoint.  When the loopback capture client (shared-mode) is initialised on
    // the same IMMDevice as the render client, calling Initialize(EXCLUSIVE) for
    // render invalidates the loopback session — captureClient_->Start() will then
    // fail with AUDCLNT_E_DEVICE_INVALIDATED.  Detect this case and force
    // shared-mode render instead.
    //
    // "Same endpoint" cases:
    //   1. inputInfo == nullptr  → capture IS the output endpoint (loopback on output).
    //   2. inputInfo != nullptr && captureIsRender &&
    //      inputInfo->wasapiId == outputInfo->wasapiId  → both point to same device.
    const bool loopbackOnSameEndpoint =
        captureIsRender &&
        (!inputInfo ||  // default: loopback on the output device itself
         (outputInfo &&
          !inputInfo->wasapiId.empty() &&
          inputInfo->wasapiId == outputInfo->wasapiId));

    const bool forceSharedRender = loopbackOnSameEndpoint;
    if (forceSharedRender && cfg.exclusiveOutput) {
        SHT_LOG_WARN("AudioEngine",
            "Capture/render share the same WASAPI endpoint; forcing shared render mode.");
    }

    // Try exclusive mode when requested; fall back to shared mode.
    renderExclusive_ = false;
    if (cfg.exclusiveOutput && !forceSharedRender) {
        hr = renderClient_->Initialize(
            AUDCLNT_SHAREMODE_EXCLUSIVE,
            AUDCLNT_STREAMFLAGS_EVENTCALLBACK,
            renderPeriod, renderPeriod,
            reinterpret_cast<WAVEFORMATEX*>(&renderWfx), nullptr);
        if (SUCCEEDED(hr)) {
            renderExclusive_ = true;
            SHT_LOG_INFO("AudioEngine", "Render: exclusive mode");
        } else {
            std::fprintf(stderr,
                         "[AudioEngine] Exclusive render failed (0x%08X) — "
                         "falling back to shared\n",
                         static_cast<unsigned>(hr));
        }
    }

    if (!renderExclusive_) {
        hr = renderClient_->Initialize(
            AUDCLNT_SHAREMODE_SHARED,
            AUDCLNT_STREAMFLAGS_EVENTCALLBACK |
            AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
            AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
            0, 0,
            reinterpret_cast<WAVEFORMATEX*>(&renderWfx), nullptr);
        if (FAILED(hr)) {
            std::fprintf(stderr,
                         "[AudioEngine] Render Initialize (shared) failed: 0x%08X\n",
                         static_cast<unsigned>(hr));
            close(); return false;
        }
    }

    if (FAILED(renderClient_->SetEventHandle(renderEvent_))) {
        std::fprintf(stderr, "[AudioEngine] SetEventHandle failed\n");
        close(); return false;
    }

    if (FAILED(renderClient_->GetBufferSize(&renderBufferFrames_))) {
        std::fprintf(stderr, "[AudioEngine] GetBufferSize failed\n");
        close(); return false;
    }

    hr = renderClient_->GetService(__uuidof(IAudioRenderClient),
                                   reinterpret_cast<void**>(&renderWriter_));
    if (FAILED(hr)) {
        std::fprintf(stderr, "[AudioEngine] GetService(IAudioRenderClient) failed: 0x%08X\n",
                     static_cast<unsigned>(hr));
        close(); return false;
    }

    // ── Store config ──────────────────────────────────────────────────────────
    engineMode_       = cfg.engineMode;
    inputChannels_    = cfg.inputChannels;
    captureChannels_  = captureChActual;
    sampleRate_       = cfg.sampleRate;
    lossTimeoutSamples_     = static_cast<uint64_t>(cfg.lossTimeoutMs     * cfg.sampleRate / 1000.0);
    returnToNeutralSamples_ = static_cast<uint64_t>(cfg.returnToNeutralMs * cfg.sampleRate / 1000.0);
    smoothingFactor_.store(cfg.smoothingFactor, std::memory_order_relaxed);
    lastSeenGeneration_ = 0;
    staleSamples_       = 0;
    smoothOrientation_  = {};
    ringWriteFrame_     = 0;
    ringReadFrame_      = 0;
    brtStatus_ = {};
    brtStatus_.available = brtContext_.isAvailable();

    // ── BRT binaural engine ───────────────────────────────────────────────────
    if (engineMode_ == AudioEngineMode::Surround71Binaural && brtContext_.isAvailable()) {
        if (brtContext_.initialize(cfg.sampleRate, static_cast<int>(cfg.bufferSize))) {
            brtStatus_.active = true;
            brtContext_.setNearField(cfg.nearFieldEnabled);
            brtContext_.setITDEnabled(cfg.itdEnabled);
            brtContext_.setInterpolationEnabled(cfg.hrtfInterpolationEnabled);
            if (!cfg.hrtfPath.empty() && !brtContext_.loadSOFA(cfg.hrtfPath)) {
                brtStatus_.lastError = brtContext_.lastError();
                if (!brtStatus_.lastError.empty()) {
                    SHT_LOG_WARN("AudioEngine", brtStatus_.lastError + " Using BRT fallback HRTF.");
                }
            }
            // Apply head radius for ITD (Woodworth model). Convert cm → metres.
            constexpr float kPi = 3.14159265358979f;
            brtContext_.setHeadRadius(cfg.headCircumferenceCm / (200.0f * kPi));
            brtStatus_.sofaLoaded    = brtContext_.isHRTFLoaded();
            brtStatus_.usingFallback = brtContext_.isUsingFallback();
        } else {
            brtStatus_.usingFallback = true;
            brtStatus_.lastError = brtContext_.lastError();
            if (brtStatus_.lastError.empty()) {
                brtStatus_.lastError = "BRT initialization failed. Using legacy binaural path.";
            }
            SHT_LOG_WARN("AudioEngine", brtStatus_.lastError);
        }
    } else if (engineMode_ == AudioEngineMode::Surround71Binaural) {
        brtStatus_.usingFallback = true;
    }

    SHT_LOG_INFO("AudioEngine",
        "Stream opened  sr=" + std::to_string(static_cast<int>(cfg.sampleRate)) +
        "  buf=" + std::to_string(cfg.bufferSize) +
        "  mode=" + (cfg.engineMode == AudioEngineMode::StereoBinaural
                         ? "stereo-binaural" : "surround71-binaural") +
        "  render_buf=" + std::to_string(renderBufferFrames_) +
        "  brt=" + (brtContext_.isAvailable() ? "on" : "off"));
    return true;
}

bool AudioEngine::start() {
    if (activeBackend_ == AudioBackend::ASIO) {
        if (!asioBackend_) return false;
        const bool ok = asioBackend_->start();
        if (ok) running_.store(true, std::memory_order_release);
        return ok;
    }
    if (!captureClient_ || !renderClient_) return false;
    dropoutCount_.store(0, std::memory_order_relaxed);

    if (const HRESULT hrCS = captureClient_->Start(); FAILED(hrCS)) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), " (hr=0x%08X)", static_cast<unsigned>(hrCS));
        SHT_LOG_ERROR("AudioEngine", std::string("Capture Start failed") + buf);
        return false;
    }
    if (const HRESULT hrRS = renderClient_->Start(); FAILED(hrRS)) {
        captureClient_->Stop();
        char buf[64];
        std::snprintf(buf, sizeof(buf), " (hr=0x%08X)", static_cast<unsigned>(hrRS));
        SHT_LOG_ERROR("AudioEngine", std::string("Render Start failed") + buf);
        return false;
    }

    running_.store(true, std::memory_order_release);
    thread_ = std::thread([this] { audioThread(); });
    SHT_LOG_INFO("AudioEngine", "Stream started");
    return true;
}

void AudioEngine::stop() {
    if (activeBackend_ == AudioBackend::ASIO) {
        if (asioBackend_) asioBackend_->stop();
        running_.store(false, std::memory_order_release);
        return;
    }
    if (!running_.exchange(false, std::memory_order_release)) return;
    if (renderEvent_) SetEvent(renderEvent_); // wake sleeping thread
    if (thread_.joinable()) thread_.join();
    if (captureClient_) captureClient_->Stop();
    if (renderClient_)  renderClient_->Stop();
}

void AudioEngine::close() {
    if (activeBackend_ == AudioBackend::ASIO) {
        if (asioBackend_) asioBackend_->close();
        running_.store(false, std::memory_order_release);
        return;
    }
    stop(); // idempotent — safe to call multiple times
    if (renderWriter_)  { renderWriter_->Release();  renderWriter_  = nullptr; }
    if (renderClient_)  { renderClient_->Release();  renderClient_  = nullptr; }
    if (renderDevice_)  { renderDevice_->Release();  renderDevice_  = nullptr; }
    if (renderEvent_)   { CloseHandle(renderEvent_); renderEvent_   = nullptr; }
    if (captureReader_) { captureReader_->Release(); captureReader_ = nullptr; }
    if (captureClient_) { captureClient_->Release(); captureClient_ = nullptr; }
    if (captureDevice_) { captureDevice_->Release(); captureDevice_ = nullptr; }
}

// ─────────────────────────────────────────────────────────────────────────────
// Audio thread helpers
// ─────────────────────────────────────────────────────────────────────────────

void AudioEngine::drainCapture() {
    UINT32 packetSize = 0;
    while (SUCCEEDED(captureReader_->GetNextPacketSize(&packetSize)) && packetSize > 0) {
        BYTE*  data      = nullptr;
        UINT32 numFrames = 0;
        DWORD  flags     = 0;

        if (FAILED(captureReader_->GetBuffer(&data, &numFrames, &flags, nullptr, nullptr)))
            break;

        const auto* src = reinterpret_cast<const float*>(data);
        // captureChannels_ = actual channels per frame in the captured buffer.
        // inputChannels_   = logical channels used by the DSP path (1 or 2 for Music mode).
        const int stride = captureChannels_;
        const int ch     = (engineMode_ == AudioEngineMode::Surround71Binaural)
                               ? static_cast<int>(kSurroundChannels) : inputChannels_;

        for (UINT32 f = 0; f < numFrames; ++f) {
            const std::size_t wi = (ringWriteFrame_ % kRingFrames) * kSurroundChannels;
            if (flags & AUDCLNT_BUFFERFLAGS_SILENT) {
                std::memset(&captureRing_[wi], 0, kSurroundChannels * sizeof(float));
            } else if (engineMode_ == AudioEngineMode::Surround71Binaural) {
                for (int c = 0; c < ch; ++c)
                    captureRing_[wi + c] = src[f * stride + c];
            } else {
                // Music mode: extract FL/FR from the loopback buffer (8ch or 2ch),
                // zero-pad remaining channels so the Ambisonics encoder sees only
                // a front-stereo source (channels 0 and 1 = front left/right).
                std::memset(&captureRing_[wi], 0, kSurroundChannels * sizeof(float));
                captureRing_[wi + 0] = (ch == 1) ? src[f * stride] : src[f * stride + 0];
                captureRing_[wi + 1] = (ch == 1) ? src[f * stride] : src[f * stride + 1];
            }
            ++ringWriteFrame_;
        }
        captureReader_->ReleaseBuffer(numFrames);
    }
}

void AudioEngine::processBlock(std::size_t frames, float* output) {
    callbackTimer_.reset();

    if (frames > kMaxBlockSize) {
        std::memset(output, 0, frames * 2 * sizeof(float));
        return;
    }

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
                const float alpha    = static_cast<float>(decay) /
                                       static_cast<float>(returnToNeutralSamples_);
                const float t = 1.0f - (alpha < 1.0f ? alpha : 1.0f);
                smoothOrientation_.yaw   *= t;
                smoothOrientation_.pitch *= t;
                smoothOrientation_.roll  *= t;
            }
        }
        orientation = smoothOrientation_;
    }

    if (bypass_.load(std::memory_order_acquire)) {
        // Bypass: output front-left/front-right from ring (no DSP).
        for (std::size_t f = 0; f < frames; ++f) {
            float l = 0.0f, r = 0.0f;
            if (ringReadFrame_ < ringWriteFrame_) {
                const std::size_t ri = (ringReadFrame_ % kRingFrames) * kSurroundChannels;
                l = captureRing_[ri + 0];
                r = captureRing_[ri + 1];
                ++ringReadFrame_;
            }
            output[f * 2 + 0] = l;
            output[f * 2 + 1] = r;
        }
        lastCallbackMs_.store(callbackTimer_.elapsedMs(), std::memory_order_relaxed);
        return;
    }

    // ── Consume from ring buffer into expandedInput_ (always 8ch) ────────────
    for (std::size_t f = 0; f < frames; ++f) {
        const std::size_t ri = (ringReadFrame_ % kRingFrames) * kSurroundChannels;
        if (ringReadFrame_ < ringWriteFrame_) {
            for (std::size_t ch = 0; ch < kSurroundChannels; ++ch)
                expandedInput_[f * kSurroundChannels + ch] = captureRing_[ri + ch];
            ++ringReadFrame_;
        } else {
            // Underrun — output silence and count the dropout.
            dropoutCount_.fetch_add(1, std::memory_order_relaxed);
            for (std::size_t ch = 0; ch < kSurroundChannels; ++ch)
                expandedInput_[f * kSurroundChannels + ch] = 0.0f;
        }
    }

    // ── Encode → B-format → binaural stereo (fallback) ────────────────────────
    // When BRT engine is available and initialized, bypass Ambisonics+BinauralRenderer.
#ifdef SHT_HAS_BRT
    if (engineMode_ == AudioEngineMode::Surround71Binaural && brtStatus_.active) {
        brtContext_.updateListenerOrientation(orientation.yaw, orientation.pitch,
                                              orientation.roll);
        brtContext_.process(expandedInput_, outLeft_, outRight_, frames);
    } else {
        ambisonics_.process(expandedInput_, frames, orientation, bformat_);
        renderer_.process(bformat_, frames, outLeft_, outRight_);
    }
#else
    ambisonics_.process(expandedInput_, frames, orientation, bformat_);
    renderer_.process(bformat_, frames, outLeft_, outRight_);
#endif

    for (std::size_t f = 0; f < frames; ++f) {
        output[f * 2 + 0] = outLeft_[f];
        output[f * 2 + 1] = outRight_[f];
    }

    lastCallbackMs_.store(callbackTimer_.elapsedMs(), std::memory_order_relaxed);
}

void AudioEngine::audioThread() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    // Raise thread priority via MMCSS for minimum latency.
    DWORD taskIndex    = 0;
    HANDLE mmcssHandle = AvSetMmThreadCharacteristicsW(L"Pro Audio", &taskIndex);

    while (running_.load(std::memory_order_acquire)) {
        const DWORD wait = WaitForSingleObjectEx(renderEvent_, 200, FALSE);

        if (!running_.load(std::memory_order_acquire)) break;
        if (wait == WAIT_TIMEOUT) continue;
        if (wait != WAIT_OBJECT_0) {
            dropoutCount_.fetch_add(1, std::memory_order_relaxed);
            continue;
        }

        drainCapture();

        UINT32 framesNeeded = renderBufferFrames_;
        if (!renderExclusive_) {
            UINT32 padding = 0;
            if (FAILED(renderClient_->GetCurrentPadding(&padding))) continue;
            framesNeeded = renderBufferFrames_ - padding;
        }
        if (framesNeeded == 0) continue;

        BYTE* renderData = nullptr;
        if (FAILED(renderWriter_->GetBuffer(framesNeeded, &renderData))) {
            dropoutCount_.fetch_add(1, std::memory_order_relaxed);
            continue;
        }

        processBlock(framesNeeded, reinterpret_cast<float*>(renderData));
        renderWriter_->ReleaseBuffer(framesNeeded, 0);
    }

    if (mmcssHandle) AvRevertMmThreadCharacteristics(mmcssHandle);
    CoUninitialize();
}

} // namespace sht

#else // ── Non-Windows stub ──────────────────────────────────────────────────

namespace sht {

AudioEngine::~AudioEngine() { stop(); close(); }
void AudioEngine::setHRTF(const HRTFLoader& loader) { renderer_.setHRTF(loader); }
bool AudioEngine::open(const AudioConfig&, const DeviceManager&) {
    std::fprintf(stderr, "[AudioEngine] WASAPI backend requires Windows\n");
    return false;
}
bool AudioEngine::start() { return false; }
void AudioEngine::stop()  { running_.store(false, std::memory_order_release); }
void AudioEngine::close() {}

} // namespace sht

#endif
