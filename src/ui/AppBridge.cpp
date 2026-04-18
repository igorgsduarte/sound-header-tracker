#include "ui/AppBridge.h"

#include "app/VirtualDeviceValidator.h"

#include <QString>
#include <QVariantMap>

namespace sht {

AppBridge::AppBridge(AppConfig config, std::string configPath, QObject* parent)
    : QObject(parent)
    , stateMachine_()
    , controller_(std::make_unique<AppController>(stateMachine_, std::move(config), std::move(configPath)))
    , pendingOutputDevice_(controller_->config().engine.outputDevice)
    , pendingInputDevice_(controller_->config().engine.inputDevice)
    , pendingSampleRate_(controller_->config().engine.sampleRate)
    , pendingBufferSize_(controller_->config().engine.bufferSize)
    , pendingExclusiveOutput_(controller_->config().engine.exclusiveOutput)
    , pendingNearFieldEnabled_(controller_->config().engine.nearFieldEnabled)
    , pendingHeadCircumferenceCm_(static_cast<double>(controller_->config().engine.headCircumferenceCm))
    , pendingItdEnabled_(controller_->config().engine.itdEnabled)
    , pendingHrtfInterpolationEnabled_(controller_->config().engine.hrtfInterpolationEnabled)
    , pendingTrackerHost_(QString::fromStdString(controller_->config().engine.trackerHost))
    , pendingTrackerPort_(controller_->config().engine.trackerPort)
    , pendingHrtfPath_(QString::fromStdString(controller_->config().engine.hrtfPath))
    , pendingSmoothingFactor_(static_cast<double>(controller_->config().engine.smoothingFactor))
    , pendingTrackerLossTimeoutMs_(controller_->config().engine.lossTimeoutMs)
    , pendingTrackerReturnToNeutralMs_(controller_->config().engine.returnToNeutralMs)
    , pendingMinimizeToTray_(controller_->config().app.minimizeToTray)
    , pendingStartWithOS_(controller_->config().app.startWithOS)
    , pendingHotkeysEnabled_(controller_->config().app.hotkeys.hotkeysEnabled)
    , pendingMode_(QString::fromStdString(
          controller_->config().activeProfileId.find("games") != std::string::npos ? "game" : "music"))
{
    controller_->initialise();
    // Sync pending device indices: initialise() may have auto-selected SHT
    // virtual audio devices, so read back the resolved values.
    pendingInputDevice_  = controller_->config().engine.inputDevice;
    pendingOutputDevice_ = controller_->config().engine.outputDevice;
    controller_->loadStartupProfile();

    // Wire state machine → appState_ bridge property so QML can react to
    // state transitions (e.g. auto-open setup wizard on GuidedSetup).
    stateMachine_.onStateChange([this](AppState /*from*/, AppState to, AppEvent /*ev*/) {
        const QString newState = QString::fromUtf8(toString(to));
        if (appState_ != newState) {
            appState_ = newState;
            emit appStateChanged();
        }
    });

    if (!controller_->startPipeline()) {
        setLastError(QString::fromStdString(controller_->lastError()));
        // Use the state machine's current state to set appState_.
        const AppState sm = stateMachine_.currentState();
        appState_ = (sm == AppState::GuidedSetup)
                        ? QStringLiteral("guided-setup")
                        : QStringLiteral("error");
    } else {
        appState_ = QStringLiteral("ready");
    }
    // Emit initial state so QML bindings update even if no transition fires.
    emit appStateChanged();

    startRadarTimer();

    // Wire global hotkey callbacks.  Callbacks marshal to the Qt event loop
    // via QueuedConnection so they are safe from the Win32 message thread.
    hotkeys_.setOnToggleProcessing([this] {
        QMetaObject::invokeMethod(this, "toggleProcessing", Qt::QueuedConnection);
    });
    hotkeys_.setOnToggleTracking([this] {
        QMetaObject::invokeMethod(this, "toggleTracking", Qt::QueuedConnection);
    });
    hotkeys_.setOnZeroTracker([this] {
        QMetaObject::invokeMethod(this, "zeroTracker", Qt::QueuedConnection);
    });
    hotkeys_.start(controller_->config().app.hotkeys);
}

AppBridge::~AppBridge() = default;

// ── Property getters ─────────────────────────────────────────────────────────

bool AppBridge::processingEnabled() const {
    return controller_->isProcessingEnabled();
}

int AppBridge::outputDeviceIndex() const {
    return controller_->config().engine.outputDevice;
}

int AppBridge::inputDeviceIndex() const {
    return controller_->config().engine.inputDevice;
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

bool AppBridge::exclusiveOutput() const {
    return controller_->config().engine.exclusiveOutput;
}

bool AppBridge::nearFieldEnabled() const {
    return controller_->config().engine.nearFieldEnabled;
}

double AppBridge::headCircumferenceCm() const {
    return static_cast<double>(controller_->config().engine.headCircumferenceCm);
}

bool AppBridge::itdEnabled() const {
    return controller_->config().engine.itdEnabled;
}

bool AppBridge::hrtfInterpolationEnabled() const {
    return controller_->config().engine.hrtfInterpolationEnabled;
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

double AppBridge::trackerLossTimeoutMs() const {
    return controller_->config().engine.lossTimeoutMs;
}

double AppBridge::trackerReturnToNeutralMs() const {
    return controller_->config().engine.returnToNeutralMs;
}

bool AppBridge::minimizeToTray() const {
    return controller_->config().app.minimizeToTray;
}

bool AppBridge::startWithOS() const {
    return controller_->config().app.startWithOS;
}

bool AppBridge::hotkeysEnabled() const {
    return controller_->config().app.hotkeys.hotkeysEnabled;
}

int AppBridge::hotkeyToggleProcessing() const {
    return controller_->config().app.hotkeys.vkToggleProcessing;
}

int AppBridge::hotkeyToggleTracking() const {
    return controller_->config().app.hotkeys.vkToggleTracking;
}

int AppBridge::hotkeyZeroTracker() const {
    return controller_->config().app.hotkeys.vkZeroTracker;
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

bool AppBridge::canEnableProcessing() const {
    return controller_->devicesConfigured();
}

bool AppBridge::trackingEnabled() const {
    return trackingEnabled_;
}

bool AppBridge::trackerReceivingData() const {
    return trackerReceivingData_;
}

bool AppBridge::pipelineRunning() const {
    return controller_->pipelineStatus().running;
}

bool AppBridge::hrtfUsingFallback() const {
    return controller_->config().engine.hrtfPath.empty();
}

bool AppBridge::driverInstalled() const {
    return controller_->driverManager().isInstalled();
}

QString AppBridge::driverStatus() const {
    return QString::fromStdString(controller_->driverManager().statusDescription());
}

QString AppBridge::lastError() const {
    return lastError_;
}

QString AppBridge::virtualDeviceStatus() const {
    VirtualDeviceValidator vdv;
    const AudioDeviceInfo* vd = vdv.findVirtualDevice(controller_->deviceManager());
    if (!vd) return QStringLiteral("missing");
    if (vd->maxInputChannels < VirtualDeviceValidator::kRequiredChannels)
        return QStringLiteral("insufficient-channels");
    if (!VirtualDeviceValidator::isVirtualByName(vd->name))
        return QStringLiteral("unnamed");
    return QStringLiteral("ok");
}

QString AppBridge::appState() const {
    return appState_;
}

double AppBridge::dspLatencyMs() const {
    return controller_->pipelineStatus().lastCallbackMs;
}

quint64 AppBridge::dropoutCount() const {
    return static_cast<quint64>(controller_->pipelineStatus().dropoutCount);
}

// ── Invokable methods ─────────────────────────────────────────────────────────

void AppBridge::toggleProcessing() {
    if (controller_->isProcessingEnabled()) {
        controller_->disableProcessing();
        setLastError(QString{});
    } else {
        if (!controller_->enableProcessing()) {
            setLastError(QString::fromStdString(controller_->lastError()));
            appState_ = QStringLiteral("error");
            emit appStateChanged();
        } else {
            setLastError(QString{});
            appState_ = QStringLiteral("ready");
            emit appStateChanged();
        }
    }
    emit processingEnabledChanged();
    emit pipelineRunningChanged();
    emit canEnableProcessingChanged();
}

void AppBridge::toggleTracking() {
    trackingEnabled_ = !trackingEnabled_;
    if (trackingEnabled_) {
        controller_->startTrackerOnPipeline();
    } else {
        controller_->stopTrackerOnPipeline();
    }
    emit trackingEnabledChanged();
    emit trackerReceivingDataChanged();
}

void AppBridge::zeroTracker() {
    controller_->zeroTrackerOnPipeline();
}

void AppBridge::saveConfig() {
    // Apply device/tracking/HRTF delta first.
    controller_->applyConfigDelta(
        pendingInputDevice_,
        pendingOutputDevice_,
        pendingTrackerHost_.toStdString(),
        pendingTrackerPort_,
        pendingHrtfPath_.toStdString(),
        trackingEnabled_
    );

    // Apply audio settings that applyConfigDelta does not cover.
    controller_->applyAudioSettings(
        pendingSampleRate_,
        pendingBufferSize_,
        static_cast<float>(pendingSmoothingFactor_),
        pendingExclusiveOutput_,
        pendingNearFieldEnabled_,
        static_cast<float>(pendingHeadCircumferenceCm_),
        pendingItdEnabled_,
        pendingHrtfInterpolationEnabled_,
        pendingTrackerLossTimeoutMs_,
        pendingTrackerReturnToNeutralMs_
    );

    // Apply app preferences (tray, start-with-OS, hotkeys).
    controller_->applyAppPreferences(pendingMinimizeToTray_, pendingStartWithOS_, pendingHotkeysEnabled_);

    // Restart hotkeys if any hotkey setting changed.
    hotkeys_.stop();
    hotkeys_.start(controller_->config().app.hotkeys);

    controller_->persistConfig();

    emit outputDeviceIndexChanged();
    emit inputDeviceIndexChanged();
    emit sampleRateChanged();
    emit bufferSizeChanged();
    emit exclusiveOutputChanged();
    emit nearFieldEnabledChanged();
    emit headCircumferenceCmChanged();
    emit itdEnabledChanged();
    emit hrtfInterpolationEnabledChanged();
    emit trackerHostChanged();
    emit trackerPortChanged();
    emit hrtfPathChanged();
    emit smoothingFactorChanged();
    emit trackerLossTimeoutMsChanged();
    emit trackerReturnToNeutralMsChanged();
    emit minimizeToTrayChanged();
    emit startWithOSChanged();
    emit hotkeysEnabledChanged();
    emit configValidChanged();
    emit canEnableProcessingChanged();
    emit pipelineRunningChanged();
}

void AppBridge::setOutputDevice(int index) {
    pendingOutputDevice_ = index;
}

void AppBridge::setInputDevice(int index) {
    pendingInputDevice_ = index;
}

void AppBridge::setSampleRate(double rate) {
    pendingSampleRate_ = rate;
}

void AppBridge::setBufferSize(int size) {
    pendingBufferSize_ = size;
}

void AppBridge::setExclusiveOutput(bool enabled) {
    pendingExclusiveOutput_ = enabled;
}

void AppBridge::setNearFieldEnabled(bool enabled) {
    pendingNearFieldEnabled_ = enabled;
}

void AppBridge::setHeadCircumferenceCm(double cm) {
    pendingHeadCircumferenceCm_ = cm;
}

void AppBridge::setItdEnabled(bool enabled) {
    pendingItdEnabled_ = enabled;
}

void AppBridge::setHrtfInterpolationEnabled(bool enabled) {
    pendingHrtfInterpolationEnabled_ = enabled;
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
    controller_->updateSmoothingFactor(static_cast<float>(v));
    // Do not emit here — emitted in saveConfig() consistent with other setters.
}

void AppBridge::setTrackerLossTimeoutMs(double ms) {
    pendingTrackerLossTimeoutMs_ = ms;
}

void AppBridge::setTrackerReturnToNeutralMs(double ms) {
    pendingTrackerReturnToNeutralMs_ = ms;
}

void AppBridge::setMinimizeToTray(bool enabled) {
    pendingMinimizeToTray_ = enabled;
}

void AppBridge::setStartWithOS(bool enabled) {
    pendingStartWithOS_ = enabled;
}

void AppBridge::setHotkeysEnabled(bool enabled) {
    pendingHotkeysEnabled_ = enabled;
}

void AppBridge::setMode(QString mode) {
    pendingMode_ = std::move(mode);

    // Switch to matching profile if one exists, then restart the pipeline.
    const auto profiles = controller_->listProfiles();
    bool switched = false;
    for (const auto& p : profiles) {
        if (QString::fromStdString(toString(p.mode)) == pendingMode_) {
            switched = controller_->switchToProfile(p.id);
            break;
        }
    }

    if (switched) {
        if (!controller_->startPipeline()) {
            setLastError(QString::fromStdString(controller_->lastError()));
            appState_ = QStringLiteral("error");
            emit appStateChanged();
        } else {
            setLastError(QString{});
        }
        emit pipelineRunningChanged();
        emit canEnableProcessingChanged();
        emit processingEnabledChanged();
    }

    emit activeModeChanged();
}

void AppBridge::refreshDevices() {
    controller_->deviceManager().refresh();
    // Append ASIO drivers (e.g. FlexASIO) — they are not WASAPI endpoints and
    // therefore don't appear in refresh(); they must be enumerated separately.
    controller_->deviceManager().refreshASIO();
    // Re-sync pending device indices after the refresh.
    pendingInputDevice_  = controller_->config().engine.inputDevice;
    pendingOutputDevice_ = controller_->config().engine.outputDevice;
    emit availableDevicesChanged();
    emit inputDeviceIndexChanged();
    emit outputDeviceIndexChanged();
    emit canEnableProcessingChanged();
    emit configValidChanged();
}

void AppBridge::dismissError() {
    controller_->clearLastError();
    setLastError(QString{});
    if (appState_ == QStringLiteral("error")) {
        appState_ = QStringLiteral("ready");
        emit appStateChanged();
    }
}

// ── Radar timer ───────────────────────────────────────────────────────────────

void AppBridge::startRadarTimer() {
    connect(&radarTimer_, &QTimer::timeout, this, &AppBridge::onRadarTick);
    radarTimer_.start(50); // ~20 Hz
}

void AppBridge::onRadarTick() {
    // Emit live status updates so QML stays in sync without explicit signals.
    const PipelineStatus ps = controller_->pipelineStatus();

    // Detect whether OpenTrack is actively sending packets by checking whether
    // the generation counter advanced since the last tick.
    const bool nowReceiving = ps.trackerActive &&
                              (ps.lastPacketGeneration != lastKnownGeneration_);
    if (nowReceiving != trackerReceivingData_) {
        trackerReceivingData_ = nowReceiving;
        emit trackerReceivingDataChanged();
    }
    lastKnownGeneration_ = ps.lastPacketGeneration;

    emit pipelineRunningChanged();
    emit dspLatencyMsChanged();
    emit dropoutCountChanged();

    if (!controller_->isSpatialRadarEnabled()) {
        return;
    }

    const SpatialRadarViewModel snapshot = controller_->spatialRadarSnapshot();

    // Update live tracking properties and notify QML.
    trackYaw_   = snapshot.headOrientation.yaw;
    trackPitch_ = snapshot.headOrientation.pitch;
    trackRoll_  = snapshot.headOrientation.roll;
    trackX_     = snapshot.headPosition.x;
    trackY_     = snapshot.headPosition.y;
    trackZ_     = snapshot.headPosition.z;
    emit trackingDataChanged();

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
        snapshot.headOrientation.pitch,
        snapshot.headPosition.x,
        snapshot.headPosition.y,
        snapshot.headPosition.z
    );
}

void AppBridge::setLastError(const QString& msg) {
    if (lastError_ != msg) {
        lastError_ = msg;
        emit lastErrorChanged();
    }
}

} // namespace sht
