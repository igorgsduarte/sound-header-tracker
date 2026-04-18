#pragma once

#include "app/Config.h"
#include "app/GlobalHotkeys.h"
#include "ui/AppController.h"
#include "ui/AppStateMachine.h"

#include <QObject>
#include <QElapsedTimer>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QString>
#include <memory>
#include <string>

namespace sht {

// ─────────────────────────────────────────────────────────────────────────────
// AppBridge
//
// QObject bridge between the C++ backend and QML frontend.
// Exposes AppController state as Q_PROPERTYs, Q_INVOKABLEs, and signals.
// Register as a QML context property ("appBridge") before loading MainWindow.qml.
// ─────────────────────────────────────────────────────────────────────────────
class AppBridge : public QObject {
    Q_OBJECT

    // Processing state
    Q_PROPERTY(bool processingEnabled READ processingEnabled NOTIFY processingEnabledChanged)

    // Device / audio config
    Q_PROPERTY(int outputDeviceIndex READ outputDeviceIndex NOTIFY outputDeviceIndexChanged)
    Q_PROPERTY(int inputDeviceIndex  READ inputDeviceIndex  NOTIFY inputDeviceIndexChanged)
    Q_PROPERTY(QStringList availableDevices READ availableDevices NOTIFY availableDevicesChanged)
    Q_PROPERTY(double sampleRate READ sampleRate NOTIFY sampleRateChanged)
    Q_PROPERTY(int bufferSize READ bufferSize NOTIFY bufferSizeChanged)
    Q_PROPERTY(bool exclusiveOutput READ exclusiveOutput NOTIFY exclusiveOutputChanged)
    Q_PROPERTY(bool nearFieldEnabled READ nearFieldEnabled NOTIFY nearFieldEnabledChanged)
    Q_PROPERTY(double headCircumferenceCm READ headCircumferenceCm NOTIFY headCircumferenceCmChanged)
    Q_PROPERTY(bool itdEnabled READ itdEnabled NOTIFY itdEnabledChanged)
    Q_PROPERTY(bool hrtfInterpolationEnabled READ hrtfInterpolationEnabled NOTIFY hrtfInterpolationEnabledChanged)

    // Tracking config
    Q_PROPERTY(QString trackerHost READ trackerHost NOTIFY trackerHostChanged)
    Q_PROPERTY(int trackerPort READ trackerPort NOTIFY trackerPortChanged)

    // HRTF
    Q_PROPERTY(QString hrtfPath READ hrtfPath NOTIFY hrtfPathChanged)

    // Smoothing
    Q_PROPERTY(double smoothingFactor READ smoothingFactor NOTIFY smoothingFactorChanged)

    // Return-to-centre timing
    Q_PROPERTY(double trackerLossTimeoutMs    READ trackerLossTimeoutMs    NOTIFY trackerLossTimeoutMsChanged)
    Q_PROPERTY(double trackerReturnToNeutralMs READ trackerReturnToNeutralMs NOTIFY trackerReturnToNeutralMsChanged)

    // System tray / start-with-OS
    Q_PROPERTY(bool minimizeToTray READ minimizeToTray NOTIFY minimizeToTrayChanged)
    Q_PROPERTY(bool startWithOS    READ startWithOS    NOTIFY startWithOSChanged)

    // Global hotkeys
    Q_PROPERTY(bool hotkeysEnabled         READ hotkeysEnabled         NOTIFY hotkeysEnabledChanged)
    Q_PROPERTY(int  hotkeyToggleProcessing READ hotkeyToggleProcessing CONSTANT)
    Q_PROPERTY(int  hotkeyToggleTracking   READ hotkeyToggleTracking   CONSTANT)
    Q_PROPERTY(int  hotkeyZeroTracker      READ hotkeyZeroTracker      CONSTANT)

    // Profile mode
    Q_PROPERTY(QString activeMode READ activeMode NOTIFY activeModeChanged)

    // True when an output device has been selected
    Q_PROPERTY(bool configValid READ configValid NOTIFY configValidChanged)

    // True when both input and output devices are configured (processing can be enabled)
    Q_PROPERTY(bool canEnableProcessing READ canEnableProcessing NOTIFY canEnableProcessingChanged)

    // True when the tracker is currently receiving data from OpenTrack
    Q_PROPERTY(bool trackerReceivingData READ trackerReceivingData NOTIFY trackerReceivingDataChanged)

    // Tracking bypass toggle (UI-level; does not restart the pipeline)
    Q_PROPERTY(bool trackingEnabled READ trackingEnabled NOTIFY trackingEnabledChanged)

    // True when the audio pipeline is actively running
    Q_PROPERTY(bool pipelineRunning READ pipelineRunning NOTIFY pipelineRunningChanged)

    // Runtime HRTF/BRT status from the active pipeline.
    Q_PROPERTY(bool hrtfUsingFallback READ hrtfUsingFallback NOTIFY pipelineRunningChanged)
    Q_PROPERTY(bool brtAvailable READ brtAvailable NOTIFY pipelineRunningChanged)
    Q_PROPERTY(bool brtActive READ brtActive NOTIFY pipelineRunningChanged)
    Q_PROPERTY(bool sofaLoaded READ sofaLoaded NOTIFY pipelineRunningChanged)
    Q_PROPERTY(QString hrtfRuntimeError READ hrtfRuntimeError NOTIFY pipelineRunningChanged)

    // SHT Virtual Audio driver status
    Q_PROPERTY(bool driverInstalled READ driverInstalled NOTIFY driverInstalledChanged)
    Q_PROPERTY(QString driverStatus READ driverStatus    NOTIFY driverInstalledChanged)

    // FlexASIO / audio backend
    Q_PROPERTY(QString audioBackend    READ audioBackend    NOTIFY audioBackendChanged)
    Q_PROPERTY(bool flexAsioInstalled  READ flexAsioInstalled NOTIFY audioBackendChanged)

    // Last pipeline or validation error message (empty when OK)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

    // Virtual device status: "ok", "missing", "insufficient-channels", "unnamed"
    Q_PROPERTY(QString virtualDeviceStatus READ virtualDeviceStatus NOTIFY availableDevicesChanged)

    // Application state string: "loading", "ready", "error", "safe-mode"
    Q_PROPERTY(QString appState READ appState NOTIFY appStateChanged)

    // DSP callback latency in milliseconds
    Q_PROPERTY(double dspLatencyMs READ dspLatencyMs NOTIFY dspLatencyMsChanged)
    Q_PROPERTY(double dspLoadPercent READ dspLoadPercent NOTIFY dspLoadPercentChanged)

    // Cumulative count of output-underflow callbacks since last pipeline start
    Q_PROPERTY(quint64 dropoutCount READ dropoutCount NOTIFY dropoutCountChanged)

    // Live head-tracking values (updated at ~20 Hz from the radar tick)
    Q_PROPERTY(float trackYaw   READ trackYaw   NOTIFY trackingDataChanged)
    Q_PROPERTY(float trackPitch READ trackPitch NOTIFY trackingDataChanged)
    Q_PROPERTY(float trackRoll  READ trackRoll  NOTIFY trackingDataChanged)
    Q_PROPERTY(float trackX     READ trackX     NOTIFY trackingDataChanged)
    Q_PROPERTY(float trackY     READ trackY     NOTIFY trackingDataChanged)
    Q_PROPERTY(float trackZ     READ trackZ     NOTIFY trackingDataChanged)
    Q_PROPERTY(double trackerUpdateRateHz READ trackerUpdateRateHz NOTIFY trackingQualityChanged)
    Q_PROPERTY(QString trackerQuality READ trackerQuality NOTIFY trackingQualityChanged)

public:
    explicit AppBridge(AppConfig config, std::string configPath, QObject* parent = nullptr);
    ~AppBridge() override;

    // ── Property getters ─────────────────────────────────────────────────────
    [[nodiscard]] bool        processingEnabled() const;
    [[nodiscard]] int         outputDeviceIndex() const;
    [[nodiscard]] int         inputDeviceIndex()  const;
    [[nodiscard]] QStringList availableDevices()  const;
    [[nodiscard]] double      sampleRate()        const;
    [[nodiscard]] int         bufferSize()        const;
    [[nodiscard]] bool        exclusiveOutput()   const;
    [[nodiscard]] bool        nearFieldEnabled()      const;
    [[nodiscard]] double      headCircumferenceCm()   const;
    [[nodiscard]] bool        itdEnabled()            const;
    [[nodiscard]] bool        hrtfInterpolationEnabled() const;
    [[nodiscard]] QString     trackerHost()       const;
    [[nodiscard]] int         trackerPort()       const;
    [[nodiscard]] QString     hrtfPath()          const;
    [[nodiscard]] double      smoothingFactor()   const;
    [[nodiscard]] double      trackerLossTimeoutMs()     const;
    [[nodiscard]] double      trackerReturnToNeutralMs() const;
    [[nodiscard]] bool        minimizeToTray()    const;
    [[nodiscard]] bool        startWithOS()       const;
    [[nodiscard]] bool        hotkeysEnabled()    const;
    [[nodiscard]] int         hotkeyToggleProcessing() const;
    [[nodiscard]] int         hotkeyToggleTracking()   const;
    [[nodiscard]] int         hotkeyZeroTracker()      const;
    [[nodiscard]] QString     activeMode()        const;
    [[nodiscard]] bool        configValid()          const;
    [[nodiscard]] bool        canEnableProcessing()  const;
    [[nodiscard]] bool        trackingEnabled()      const;
    [[nodiscard]] bool        trackerReceivingData() const;
    [[nodiscard]] bool        pipelineRunning()      const;
    [[nodiscard]] bool        hrtfUsingFallback()    const;
    [[nodiscard]] bool        brtAvailable()         const;
    [[nodiscard]] bool        brtActive()            const;
    [[nodiscard]] bool        sofaLoaded()           const;
    [[nodiscard]] QString     hrtfRuntimeError()     const;
    [[nodiscard]] bool        driverInstalled()      const;
    [[nodiscard]] QString     driverStatus()         const;
    [[nodiscard]] QString     audioBackend()         const;
    [[nodiscard]] bool        flexAsioInstalled()    const;
    [[nodiscard]] QString     lastError()            const;
    [[nodiscard]] QString     virtualDeviceStatus()  const;
    [[nodiscard]] QString     appState()             const;
    [[nodiscard]] double      dspLatencyMs()         const;
    [[nodiscard]] double      dspLoadPercent()       const;
    [[nodiscard]] quint64     dropoutCount()         const;
    [[nodiscard]] float       trackYaw()             const { return trackYaw_; }
    [[nodiscard]] float       trackPitch()           const { return trackPitch_; }
    [[nodiscard]] float       trackRoll()            const { return trackRoll_; }
    [[nodiscard]] float       trackX()               const { return trackX_; }
    [[nodiscard]] float       trackY()               const { return trackY_; }
    [[nodiscard]] float       trackZ()               const { return trackZ_; }
    [[nodiscard]] double      trackerUpdateRateHz()  const;
    [[nodiscard]] QString     trackerQuality()       const;

    // ── Invokable methods ─────────────────────────────────────────────────────
    Q_INVOKABLE void toggleProcessing();
    Q_INVOKABLE void toggleTracking();
    Q_INVOKABLE void zeroTracker();
    Q_INVOKABLE void saveConfig();
    Q_INVOKABLE void setOutputDevice(int index);
    Q_INVOKABLE void setInputDevice(int index);
    Q_INVOKABLE void setSampleRate(double rate);
    Q_INVOKABLE void setBufferSize(int size);
    Q_INVOKABLE void setExclusiveOutput(bool enabled);
    Q_INVOKABLE void setNearFieldEnabled(bool enabled);
    Q_INVOKABLE void setHeadCircumferenceCm(double cm);
    Q_INVOKABLE void setItdEnabled(bool enabled);
    Q_INVOKABLE void setHrtfInterpolationEnabled(bool enabled);
    Q_INVOKABLE void setTrackerHost(QString host);
    Q_INVOKABLE void setTrackerPort(int port);
    Q_INVOKABLE void setHrtfPath(QString path);
    Q_INVOKABLE void setSmoothingFactor(double v);
    Q_INVOKABLE void setTrackerLossTimeoutMs(double ms);
    Q_INVOKABLE void setTrackerReturnToNeutralMs(double ms);
    Q_INVOKABLE void setMinimizeToTray(bool enabled);
    Q_INVOKABLE void setStartWithOS(bool enabled);
    Q_INVOKABLE void setHotkeysEnabled(bool enabled);
    Q_INVOKABLE void setMode(QString mode);
    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void dismissError();
    Q_INVOKABLE void activateFlexASIO();

signals:
    void processingEnabledChanged();
    void canEnableProcessingChanged();
    void trackingEnabledChanged();
    void trackerReceivingDataChanged();
    void pipelineRunningChanged();
    void outputDeviceIndexChanged();
    void inputDeviceIndexChanged();
    void availableDevicesChanged();
    void sampleRateChanged();
    void bufferSizeChanged();
    void exclusiveOutputChanged();
    void nearFieldEnabledChanged();
    void headCircumferenceCmChanged();
    void itdEnabledChanged();
    void hrtfInterpolationEnabledChanged();
    void trackerHostChanged();
    void trackerPortChanged();
    void hrtfPathChanged();
    void smoothingFactorChanged();
    void trackerLossTimeoutMsChanged();
    void trackerReturnToNeutralMsChanged();
    void minimizeToTrayChanged();
    void startWithOSChanged();
    void hotkeysEnabledChanged();
    void activeModeChanged();
    void configValidChanged();
    void driverInstalledChanged();
    void lastErrorChanged();
    void audioBackendChanged();
    void appStateChanged();
    void dspLatencyMsChanged();
    void dspLoadPercentChanged();
    void dropoutCountChanged();
    void trackingQualityChanged();

    // Emitted at ~20 Hz when live tracking values update.
    void trackingDataChanged();

    // Emitted at ~20 Hz for the visualization canvas.
    // sources: list of maps with keys "azimuth", "elevation", "intensity", "color"
    // headX/headY/headZ: head position in centimetres from OpenTrack
    void radarUpdated(QVariantList sources, float yaw, float pitch,
                      float headX, float headY, float headZ);

private:
    void startRadarTimer();
    void onRadarTick();
    void setLastError(const QString& msg);

    AppStateMachine           stateMachine_;
    std::unique_ptr<AppController> controller_;

    // Pending edits (applied on saveConfig())
    int     pendingOutputDevice_;
    int     pendingInputDevice_;
    double  pendingSampleRate_;
    int     pendingBufferSize_;
    bool    pendingExclusiveOutput_;
    bool    pendingNearFieldEnabled_;
    double  pendingHeadCircumferenceCm_;
    bool    pendingItdEnabled_;
    bool    pendingHrtfInterpolationEnabled_;
    QString pendingTrackerHost_;
    int     pendingTrackerPort_;
    QString pendingHrtfPath_;
    double  pendingSmoothingFactor_;
    double  pendingTrackerLossTimeoutMs_;
    double  pendingTrackerReturnToNeutralMs_;
    bool    pendingMinimizeToTray_;
    bool    pendingStartWithOS_;
    bool    pendingHotkeysEnabled_;
    QString pendingMode_;

    bool    trackingEnabled_{true};
    QString lastError_;
    QString appState_{"loading"};

    // Cached live tracking values (updated at ~20 Hz in onRadarTick).
    float   trackYaw_{0.0f};
    float   trackPitch_{0.0f};
    float   trackRoll_{0.0f};
    float   trackX_{0.0f};
    float   trackY_{0.0f};
    float   trackZ_{0.0f};
    double  trackerUpdateRateHz_{0.0};
    QString trackerQuality_{"red"};
    QString runtimePipelineError_;

    // Cached generation counter from the last radar tick; used to detect
    // whether OpenTrack is actively sending packets (not just socket-bound).
    uint32_t lastKnownGeneration_{0};
    uint32_t lastRateSampleGeneration_{0};
    bool     trackerReceivingData_{false};
    QElapsedTimer trackerRateWindow_;

    QTimer radarTimer_;

    GlobalHotkeys hotkeys_;
};

} // namespace sht
