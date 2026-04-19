# ─────────────────────────────────────────────────────────────────────────────
# Source files
# ─────────────────────────────────────────────────────────────────────────────
set(SHT_SOURCES
    src/app/Bootstrap.cpp
    src/app/Config.cpp
    src/app/DependencyValidator.cpp
    src/app/ModeCapabilities.cpp
    src/app/PresetCatalog.cpp
    src/app/ProfileStore.cpp
    src/app/RuntimeContract.cpp
    src/audio/AudioEngine.cpp
    src/audio/Ambisonics.cpp
    src/audio/BinauralRenderer.cpp
    src/audio/DeviceManager.cpp
    src/audio/WASAPIContext.cpp
    src/dsp/Convolution.cpp
    src/dsp/SpatialMath.cpp
    src/hrtf/HRTFLoader.cpp
    src/pipeline/GameModePipeline.cpp
    src/pipeline/MusicModePipeline.cpp
    src/tracking/OpenTrackUDP.cpp
    # Phase 3 — Desktop shell / UI presenter layer
    src/ui/AppStateMachine.cpp
    src/ui/SplashPresenter.cpp
    src/ui/SetupWizardPresenter.cpp
    src/ui/AppController.cpp
    # Phase 4 – Music mode
    src/app/MusicModeValidator.cpp
    # Phase 4 – Games mode
    src/app/GameModeReadiness.cpp
    src/app/GameOnboarding.cpp
    src/app/VirtualDeviceValidator.cpp
    src/app/DriverManager.cpp
    src/app/ASIODriverValidator.cpp
    # ASIO audio backend
    src/audio/ASIOContext.cpp
    src/audio/ASIOBackend.cpp
    # BRT binaural engine
    src/audio/BRTContext.cpp
    # Utility
    src/util/Logger.cpp
    # Phase 5 — Global Hotkeys
    src/app/GlobalHotkeys.cpp
)
