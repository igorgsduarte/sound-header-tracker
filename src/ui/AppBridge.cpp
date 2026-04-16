#include "ui/AppBridge.h"

#include <QString>
#include <QVariantMap>

namespace sht {

AppBridge::AppBridge(AppConfig config, std::string configPath, QObject* parent)
    : QObject(parent)
    , stateMachine_()
    , controller_(std::make_unique<AppController>(stateMachine_, std::move(config), std::move(configPath)))
    , pendingOutputDevice_(controller_->config().engine.outputDevice)
    , pendingSampleRate_(controller_->config().engine.sampleRate)
    , pendingBufferSize_(controller_->config().engine.bufferSize)
    , pendingTrackerHost_(QString::fromStdString(controller_->config().engine.trackerHost))
    , pendingTrackerPort_(controller_->config().engine.trackerPort)
    , pendingHrtfPath_(QString::fromStdString(controller_->config().engine.hrtfPath))
    , pendingSmoothingFactor_(static_cast<double>(controller_->config().engine.smoothingFactor))
    , pendingMode_(QString::fromStdString(
          controller_->config().activeProfileId.find("games") != std::string::npos ? "game" : "music"))
{
    controller_->initialise();
    controller_->loadStartupProfile();
    controller_->startPipeline();
    startRadarTimer();
}

AppBridge::~AppBridge() = default;

// ── Property getters ─────────────────────────────────────────────────────────

bool AppBridge::processingEnabled() const {
    return controller_->isProcessingEnabled();
}

int AppBridge::outputDeviceIndex() const {
    return controller_->config().engine.outputDevice;
}

QStringList AppBridge::availableDevices() const {
    QStringList result;
    for (const auto& dev : controller_->listDevices()) {
        result.append(QString::fromStdString(dev.name));
    }
    return result;
}

double AppBridge::sampleRate() const {
    return controller_->config().engine.sampleRate;
}

int AppBridge::bufferSize() const {
    return controller_->config().engine.bufferSize;
}

QString AppBridge::trackerHost() const {
    return QString::fromStdString(controller_->config().engine.trackerHost);
}

int AppBridge::trackerPort() const {
    return controller_->config().engine.trackerPort;
}

QString AppBridge::hrtfPath() const {
    return QString::fromStdString(controller_->config().engine.hrtfPath);
}

double AppBridge::smoothingFactor() const {
    return static_cast<double>(controller_->config().engine.smoothingFactor);
}

QString AppBridge::activeMode() const {
    const auto profile = controller_->activeProfile();
    if (profile.has_value()) {
        return QString::fromStdString(toString(profile->mode));
    }
    return QStringLiteral("music");
}

bool AppBridge::configValid() const {
    return controller_->config().engine.outputDevice >= 0;
}

// ── Invokable methods ─────────────────────────────────────────────────────────

void AppBridge::toggleProcessing() {
    if (controller_->isProcessingEnabled()) {
        controller_->disableProcessing();
    } else {
        controller_->enableProcessing();
    }
    emit processingEnabledChanged();
}

void AppBridge::saveConfig() {
    // Apply device/tracking/HRTF delta first.
    controller_->applyConfigDelta(
        controller_->config().engine.inputDevice,
        pendingOutputDevice_,
        pendingTrackerHost_.toStdString(),
        pendingTrackerPort_,
        pendingHrtfPath_.toStdString(),
        false
    );

    // Apply audio settings that applyConfigDelta does not cover.
    controller_->applyAudioSettings(
        pendingSampleRate_,
        pendingBufferSize_,
        static_cast<float>(pendingSmoothingFactor_)
    );

    controller_->persistConfig();

    emit outputDeviceIndexChanged();
    emit sampleRateChanged();
    emit bufferSizeChanged();
    emit trackerHostChanged();
    emit trackerPortChanged();
    emit hrtfPathChanged();
    emit smoothingFactorChanged();
    emit configValidChanged();
}

void AppBridge::setOutputDevice(int index) {
    pendingOutputDevice_ = index;
}

void AppBridge::setSampleRate(double rate) {
    pendingSampleRate_ = rate;
}

void AppBridge::setBufferSize(int size) {
    pendingBufferSize_ = size;
}

void AppBridge::setTrackerHost(QString host) {
    pendingTrackerHost_ = std::move(host);
}

void AppBridge::setTrackerPort(int port) {
    pendingTrackerPort_ = port;
}

void AppBridge::setHrtfPath(QString path) {
    pendingHrtfPath_ = std::move(path);
}

void AppBridge::setSmoothingFactor(double v) {
    pendingSmoothingFactor_ = v;
    // Do not emit here — emitted in saveConfig() consistent with other setters.
}

void AppBridge::setMode(QString mode) {
    pendingMode_ = std::move(mode);

    // Switch to matching profile if one exists
    const auto profiles = controller_->listProfiles();
    for (const auto& p : profiles) {
        if (QString::fromStdString(toString(p.mode)) == pendingMode_) {
            controller_->switchToProfile(p.id);
            break;
        }
    }
    emit activeModeChanged();
}

// ── Radar timer ───────────────────────────────────────────────────────────────

void AppBridge::startRadarTimer() {
    connect(&radarTimer_, &QTimer::timeout, this, &AppBridge::onRadarTick);
    radarTimer_.start(50); // ~20 Hz
}

void AppBridge::onRadarTick() {
    if (!controller_->isSpatialRadarEnabled()) {
        return;
    }

    const SpatialRadarViewModel snapshot = controller_->spatialRadarSnapshot();

    QVariantList sources;
    sources.reserve(static_cast<int>(snapshot.sources.size()));
    for (const auto& src : snapshot.sources) {
        QVariantMap entry;
        entry[QStringLiteral("azimuth")]   = static_cast<double>(src.azimuthDeg);
        entry[QStringLiteral("elevation")] = static_cast<double>(src.elevationDeg);
        entry[QStringLiteral("intensity")] = static_cast<double>(src.intensity);
        entry[QStringLiteral("color")]     = static_cast<unsigned int>(src.colorRGBA);
        sources.append(entry);
    }

    emit radarUpdated(
        sources,
        snapshot.headOrientation.yaw,
        snapshot.headOrientation.pitch
    );
}

} // namespace sht
