#include "audio/BRTContext.h"

#include <cstdio>
#include <cstring>
#include <cmath>
#include <numbers>

#ifdef SHT_HAS_BRT

#include <BRTLibrary.h>
#include <Readers/SofaReader.hpp>

namespace {

// ─────────────────────────────────────────────────────────────────────────────
// 7.1 source positions (azimuth deg, elevation deg, distance m).
// Convention: azimuth 0 = front, positive = left, negative = right.
// ─────────────────────────────────────────────────────────────────────────────
struct SourcePos { float azDeg; float elDeg; float distM; };

constexpr std::array<SourcePos, 8> k71Positions = {{
    {  30.0f, 0.0f, 0.70f },  // CH0  Front Left
    { -30.0f, 0.0f, 0.70f },  // CH1  Front Right
    {   0.0f, 0.0f, 0.70f },  // CH2  Centre
    {   0.0f, 0.0f, 0.70f },  // CH3  LFE — mixed directly, position unused
    { 110.0f, 0.0f, 0.70f },  // CH4  Rear Left
    {-110.0f, 0.0f, 0.70f },  // CH5  Rear Right
    {  90.0f, 0.0f, 0.70f },  // CH6  Side Left
    { -90.0f, 0.0f, 0.70f },  // CH7  Side Right
}};

Common::CVector3 sphericalToCartesian(float azDeg, float elDeg, float distM) {
    const float az = azDeg * static_cast<float>(std::numbers::pi) / 180.0f;
    const float el = elDeg * static_cast<float>(std::numbers::pi) / 180.0f;
    // BRT convention: x = front, y = left, z = up
    return Common::CVector3(
        distM * std::cos(el) * std::cos(az),   // x (front component)
        distM * std::cos(el) * std::sin(az),   // y (left component)
        distM * std::sin(el)                    // z (up component)
    );
}

} // namespace

#endif // SHT_HAS_BRT

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// Pimpl: BRT-specific state, hidden from the header
// ─────────────────────────────────────────────────────────────────────────────

#ifdef SHT_HAS_BRT

struct BRTContext::Impl {
    Common::CGlobalParameters                                               globalParams;
    BRTBase::CBRTManager                                                    manager;
    std::shared_ptr<BRTBase::CListener>                                     listener;
    std::shared_ptr<BRTListenerModel::CListenerDirectHRTFConvolutionModel>  listenerModel;
    std::shared_ptr<BRTServices::CSphericalInterpolatedFIRTable>            hrtf;
    std::array<
        std::shared_ptr<BRTSourceModel::CSourceOmnidirectionalModel>, 8>    sources;

    // Pre-allocated RT buffers — sized in initialize(), never resized in process()
    std::array<CMonoBuffer<float>, 8>   sourceBufs;
    CMonoBuffer<float>                  outBufL;
    CMonoBuffer<float>                  outBufR;

    int    bufferSize   = 256;
    bool   initialized  = false;
    bool   hrtfLoaded   = false;
    bool   usingFallback = true;
    std::string lastError;
};

#else

struct BRTContext::Impl {
    // Stub — BRT not compiled in
    bool initialized  = false;
    bool hrtfLoaded   = false;
    bool usingFallback = true;
    std::string lastError;
};

#endif // SHT_HAS_BRT

// ─────────────────────────────────────────────────────────────────────────────

BRTContext::BRTContext()  : impl_(std::make_unique<Impl>()) {}
BRTContext::~BRTContext() = default;

// ─────────────────────────────────────────────────────────────────────────────

bool BRTContext::initialize(double sampleRate, int bufferSize) {
#ifndef SHT_HAS_BRT
    (void)sampleRate; (void)bufferSize;
    impl_->lastError = "BRT support is not available in this build.";
    return false;
#else
    impl_->lastError.clear();
    impl_->bufferSize = bufferSize;
    impl_->hrtfLoaded = false;
    impl_->usingFallback = true;
    impl_->hrtf.reset();

    // ── Global parameters ────────────────────────────────────────────────────
    impl_->globalParams.SetSampleRate(static_cast<float>(sampleRate));
    impl_->globalParams.SetBufferSize(static_cast<int>(bufferSize));

    // ── Listener ─────────────────────────────────────────────────────────────
    impl_->manager.BeginSetup();
    impl_->listener = impl_->manager.CreateListener<BRTBase::CListener>("sht_listener");
    impl_->manager.EndSetup();

    if (!impl_->listener) {
        impl_->lastError = "Failed to create BRT listener.";
        std::fprintf(stderr, "[BRTContext] Failed to create BRT listener\n");
        return false;
    }

    // Set listener at origin, facing front (+X), no rotation yet
    Common::CTransform listenerTransform;
    listenerTransform.SetPosition(Common::CVector3(0.0f, 0.0f, 0.0f));
    listenerTransform.SetOrientation(Common::CQuaternion::UNIT());
    impl_->listener->SetListenerTransform(listenerTransform);

    // ── Listener model (HRTF convolution) ────────────────────────────────────
    impl_->manager.BeginSetup();
    impl_->listenerModel =
        impl_->manager.CreateListenerModel<
            BRTListenerModel::CListenerDirectHRTFConvolutionModel>("sht_hrtf_model");
    impl_->manager.EndSetup();

    if (!impl_->listenerModel) {
        impl_->lastError = "Failed to create BRT listener model.";
        std::fprintf(stderr, "[BRTContext] Failed to create BRT listener model\n");
        return false;
    }

    // Connect listener → model
    impl_->manager.BeginSetup();
    impl_->listener->ConnectListenerModel("sht_hrtf_model");
    impl_->manager.EndSetup();

    // Enable spatialization + interpolation + ITD; near-field on by default
    impl_->listenerModel->EnableSpatialization();
    impl_->listenerModel->EnableInterpolation();
    impl_->listenerModel->EnableNearFieldEffect();
    impl_->listenerModel->EnableITDSimulation();
    impl_->listenerModel->DisableParallaxCorrection();

    // ── 8 Surround sources ───────────────────────────────────────────────────
    for (int ch = 0; ch < 8; ++ch) {
        if (ch == 3) continue;  // LFE bypasses HRTF

        const std::string id = "sht_src_" + std::to_string(ch);
        impl_->manager.BeginSetup();
        impl_->sources[ch] =
            impl_->manager.CreateSoundSource<
                BRTSourceModel::CSourceOmnidirectionalModel>(id);
        impl_->listenerModel->ConnectSoundSource(id);
        impl_->manager.EndSetup();

        if (!impl_->sources[ch]) {
            impl_->lastError = "Failed to create BRT source model.";
            std::fprintf(stderr, "[BRTContext] Failed to create source %d\n", ch);
            return false;
        }

        // Set fixed world position
        Common::CTransform t;
        t.SetPosition(sphericalToCartesian(
            k71Positions[ch].azDeg,
            k71Positions[ch].elDeg,
            k71Positions[ch].distM));
        impl_->sources[ch]->SetSourceTransform(t);
    }

    // ── Pre-allocate RT buffers ───────────────────────────────────────────────
    for (int ch = 0; ch < 8; ++ch) {
        if (ch == 3) continue;
        impl_->sourceBufs[ch].resize(static_cast<std::size_t>(bufferSize), 0.0f);
    }
    impl_->outBufL.resize(static_cast<std::size_t>(bufferSize), 0.0f);
    impl_->outBufR.resize(static_cast<std::size_t>(bufferSize), 0.0f);

    impl_->initialized = true;
    impl_->lastError.clear();
    std::fprintf(stderr, "[BRTContext] Initialized — sr=%.0f buf=%d\n", sampleRate,
                 bufferSize);
    return true;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────

bool BRTContext::loadSOFA(const std::string& path) {
#ifndef SHT_HAS_BRT
    (void)path;
    impl_->lastError = "BRT support is not available in this build.";
    return false;
#else
    impl_->lastError.clear();
    if (!impl_->initialized || !impl_->listenerModel) {
        impl_->lastError = "BRT context is not initialized.";
        return false;
    }

    auto hrtf = std::make_shared<BRTServices::CSphericalInterpolatedFIRTable>();
    bool loaded = false;

    // Use BRT's own SofaReader which delegates to libmysofa internally
    BRTReaders::CSOFAReader sofaReader;
    loaded = sofaReader.ReadHRTFFromSofa(path, hrtf,
        /*spatialResolution=*/ 128,
        BRTServices::TEXTRAPOLATION_METHOD::nearest_point);

    if (!loaded) {
        impl_->hrtf.reset();
        impl_->hrtfLoaded = false;
        impl_->usingFallback = true;
        impl_->lastError = "Failed to load SOFA file: " + path;
        std::fprintf(stderr, "[BRTContext] SOFA load failed: %s\n", path.c_str());
        return false;
    }

    impl_->manager.BeginSetup();
    impl_->listenerModel->SetHRTF(hrtf);
    impl_->manager.EndSetup();

    impl_->hrtf         = hrtf;  // keep reference so SetHeadRadius can be called later
    impl_->hrtfLoaded   = true;
    impl_->usingFallback = false;
    impl_->lastError.clear();
    std::fprintf(stderr, "[BRTContext] HRTF loaded from SOFA: %s\n", path.c_str());
    return true;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────

void BRTContext::setNearField(bool enabled) noexcept {
#ifdef SHT_HAS_BRT
    if (!impl_->listenerModel) return;
    if (enabled)
        impl_->listenerModel->EnableNearFieldEffect();
    else
        impl_->listenerModel->DisableNearFieldEffect();
#else
    (void)enabled;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────

void BRTContext::setHeadRadius(float radiusM) noexcept {
#ifdef SHT_HAS_BRT
    if (!impl_->hrtf) return;
    if (radiusM > 0.0f)
        impl_->hrtf->SetHeadRadius(radiusM);
#else
    (void)radiusM;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────

void BRTContext::setITDEnabled(bool enabled) noexcept {
#ifdef SHT_HAS_BRT
    if (!impl_->listenerModel) return;
    if (enabled)
        impl_->listenerModel->EnableITDSimulation();
    else
        impl_->listenerModel->DisableITDSimulation();
#else
    (void)enabled;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────

void BRTContext::setInterpolationEnabled(bool enabled) noexcept {
#ifdef SHT_HAS_BRT
    if (!impl_->listenerModel) return;
    if (enabled)
        impl_->listenerModel->EnableInterpolation();
    else
        impl_->listenerModel->DisableInterpolation();
#else
    (void)enabled;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────

void BRTContext::updateListenerOrientation(float yawDeg, float pitchDeg,
                                           float rollDeg) noexcept {
#ifdef SHT_HAS_BRT
    if (!impl_->listener) return;

    constexpr float kDeg2Rad = static_cast<float>(std::numbers::pi) / 180.0f;
    // BRT FromYawPitchRoll: yaw+ = rotate RIGHT (CW from above in x=front,y=left,z=up).
    // SHT convention:       yaw+ = rotate LEFT.
    // Negate yaw to align the two conventions so world-anchored audio tracks correctly.
    const float yaw   = -yawDeg  * kDeg2Rad;
    const float pitch =  pitchDeg * kDeg2Rad;
    const float roll  =  rollDeg  * kDeg2Rad;

    // Construct the listener quaternion and apply it.
    const Common::CQuaternion q = Common::CQuaternion::FromYawPitchRoll(yaw, pitch, roll);
    Common::CTransform t;
    t.SetPosition(Common::CVector3(0.0f, 0.0f, 0.0f));
    t.SetOrientation(q);
    impl_->listener->SetListenerTransform(t);
#else
    (void)yawDeg; (void)pitchDeg; (void)rollDeg;
#endif
}

// ─────────────────────────────────────────────────────────────────────────────

void BRTContext::process(const float* input8ch, float* outL, float* outR,
                         std::size_t frames) noexcept {
#ifdef SHT_HAS_BRT
    if (!impl_->initialized) {
        std::memset(outL, 0, frames * sizeof(float));
        std::memset(outR, 0, frames * sizeof(float));
        return;
    }

    // ── Fill BRT source buffers (channels 0-2, 4-7) ─────────────────────────
    for (int ch = 0; ch < 8; ++ch) {
        if (ch == 3) continue;  // LFE handled below
        float* dst = impl_->sourceBufs[ch].data();
        for (std::size_t f = 0; f < frames; ++f)
            dst[f] = input8ch[f * 8 + ch];
        impl_->sources[ch]->SetBuffer(impl_->sourceBufs[ch]);
    }

    // ── BRT processing ───────────────────────────────────────────────────────
    impl_->manager.ProcessAll();

    // ── Retrieve binaural output ─────────────────────────────────────────────
    impl_->listener->GetBuffers(impl_->outBufL, impl_->outBufR);

    // ── Copy to output ───────────────────────────────────────────────────────
    const float* srcL = impl_->outBufL.data();
    const float* srcR = impl_->outBufR.data();
    std::memcpy(outL, srcL, frames * sizeof(float));
    std::memcpy(outR, srcR, frames * sizeof(float));

    // ── LFE (CH3): mix directly to both outputs at -10 dB ───────────────────
    constexpr float kLfeGain = 0.316f;  // -10 dB
    for (std::size_t f = 0; f < frames; ++f) {
        const float lfe = input8ch[f * 8 + 3] * kLfeGain;
        outL[f] += lfe;
        outR[f] += lfe;
    }
#else
    (void)input8ch;
    std::memset(outL, 0, frames * sizeof(float));
    std::memset(outR, 0, frames * sizeof(float));
#endif
}

// ─────────────────────────────────────────────────────────────────────────────

bool BRTContext::isAvailable() const noexcept {
#ifdef SHT_HAS_BRT
    return true;
#else
    return false;
#endif
}

bool BRTContext::isHRTFLoaded() const noexcept {
    return impl_->hrtfLoaded;
}

bool BRTContext::isUsingFallback() const noexcept {
    return impl_->usingFallback;
}

const std::string& BRTContext::lastError() const noexcept {
    return impl_->lastError;
}

} // namespace sht
