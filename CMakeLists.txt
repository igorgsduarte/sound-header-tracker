cmake_minimum_required(VERSION 3.20)
project(SHT VERSION 1.0.0 LANGUAGES CXX)

# ─────────────────────────────────────────────────────────────────────────────
# Global settings
# ─────────────────────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt MOC/RCC auto-generation — only needed when building the GUI
if(SHT_BUILD_GUI)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC ON)
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Option to enable native CPU optimizations.
# Default: OFF for distributable builds, ON for local development.
# When OFF, uses portable x86-64-v2 baseline (SSE3, SSSE3, SSE4.1, SSE4.2, POPCNT).
option(SHT_NATIVE_OPTIMIZATIONS "Enable -march=native for maximum performance on build machine (not portable)" OFF)

# Enable LTO for Release builds
include(CheckIPOSupported)
check_ipo_supported(RESULT _ipo_ok OUTPUT _ipo_err)
if(_ipo_ok AND CMAKE_BUILD_TYPE MATCHES "Release")
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Dependencies
# ─────────────────────────────────────────────────────────────────────────────

# Qt6 (cross-platform QML UI) — required for the main GUI, optional for tests
option(SHT_BUILD_GUI "Build the Qt6 QML GUI (requires Qt6)" ON)

if(SHT_BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick Qml QuickControls2)
    message(STATUS "Qt6 found: ${Qt6_VERSION}")
else()
    message(STATUS "SHT_BUILD_GUI=OFF — skipping Qt6 GUI")
endif()

# Eigen (header-only)
# Accept any Eigen3 version provided by the system/vcpkg (vcpkg installed Eigen 5+)
find_package(Eigen3 REQUIRED NO_MODULE)

# PortAudio removed — SHT uses native WASAPI on Windows.

# nlohmann/json (header-only, for config parsing)
find_package(nlohmann_json 3.2.0 QUIET)
if(NOT nlohmann_json_FOUND)
    # Try to find the single-include version
    find_path(NLOHMANN_JSON_INCLUDE_DIR nlohmann/json.hpp
        PATHS
            ${CMAKE_SOURCE_DIR}/extern/nlohmann
            /usr/include
            /usr/local/include
    )
    if(NLOHMANN_JSON_INCLUDE_DIR)
        add_library(nlohmann_json INTERFACE)
        target_include_directories(nlohmann_json INTERFACE ${NLOHMANN_JSON_INCLUDE_DIR})
        add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)
        set(nlohmann_json_FOUND TRUE)
    else()
        message(FATAL_ERROR
            "nlohmann/json not found.\n"
            "  Option A: apt install nlohmann-json3-dev\n"
            "  Option B: place json.hpp in extern/nlohmann/nlohmann/json.hpp\n"
        )
    endif()
endif()

# FFTW3 (optional — improves convolution performance)
find_package(PkgConfig QUIET)
find_library(FFTW3_LIBRARY NAMES fftw3f fftw3)
if(FFTW3_LIBRARY)
    add_compile_definitions(SHT_HAS_FFTW)
    message(STATUS "FFTW3 found: ${FFTW3_LIBRARY}")
else()
    message(STATUS "FFTW3 not found — using time-domain convolution fallback")
endif()

# ─────────────────────────────────────────────────────────────────────────────
# Dear ImGui (Win32 + OpenGL3 backend) — optional, only used by ImGuiAppShell
# ─────────────────────────────────────────────────────────────────────────────
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/extern/imgui)
set(IMPLOT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/extern/implot)

if(EXISTS "${IMGUI_DIR}/imgui.cpp")
    add_library(imgui STATIC
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
    )
    if(WIN32)
        target_sources(imgui PRIVATE
            ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
            ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
        )
    endif()
    target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)

    add_library(implot STATIC
        ${IMPLOT_DIR}/implot.cpp
        ${IMPLOT_DIR}/implot_items.cpp
    )
    target_include_directories(implot PUBLIC ${IMPLOT_DIR})
    target_link_libraries(implot PUBLIC imgui)
    set(SHT_HAS_IMGUI TRUE)
    message(STATUS "ImGui found in extern/ — ImGuiAppShell will be available")
else()
    # Create stub interface targets so other targets can link without errors.
    add_library(imgui INTERFACE)
    add_library(implot INTERFACE)
    set(SHT_HAS_IMGUI FALSE)
    message(STATUS "ImGui not found in extern/ — ImGuiAppShell is not available")
endif()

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

# ─────────────────────────────────────────────────────────────────────────────
# Static library (shared between main exe and tests)
# ─────────────────────────────────────────────────────────────────────────────
add_library(sht_lib STATIC ${SHT_SOURCES})

target_include_directories(sht_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/extern/asio-sdk
)

# ASIO SDK detection: enable ASIO host code when asio_iface.h is present.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/extern/asio-sdk/asio_iface.h")
    target_compile_definitions(sht_lib PUBLIC SHT_HAS_ASIO)
    message(STATUS "ASIO SDK found — ASIO backend enabled")
else()
    message(STATUS "ASIO SDK not found in extern/asio-sdk/ — ASIO backend disabled (WASAPI only)")
endif()

# ─────────────────────────────────────────────────────────────────────────────
# BRTLibrary detection (header-only, GPL-3)
# ─────────────────────────────────────────────────────────────────────────────
set(BRT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/extern/brtlibrary)
if(EXISTS "${BRT_DIR}/include/BRTLibrary.h")
    add_library(brtlibrary INTERFACE)
    target_include_directories(brtlibrary INTERFACE
        ${BRT_DIR}/include
        ${BRT_DIR}/include/third_party_libraries
        ${BRT_DIR}/include/third_party_libraries/eigen
        ${BRT_DIR}/include/third_party_libraries/libmysofa/include
        ${BRT_DIR}/include/third_party_libraries/boost_circular_buffer
    )

    if(WIN32)
        set(BRT_MYSOFA_DIR ${BRT_DIR}/include/third_party_libraries/libmysofa/lib/vs/x64)
        target_link_libraries(brtlibrary INTERFACE
            optimized ${BRT_MYSOFA_DIR}/Release/mysofa.lib
            debug     ${BRT_MYSOFA_DIR}/Debug/mysofa.lib
            optimized ${BRT_MYSOFA_DIR}/Release/zlibstatic.lib
            debug     ${BRT_MYSOFA_DIR}/Debug/zlibstaticd.lib
        )
    endif()

    target_compile_definitions(brtlibrary INTERFACE SHT_HAS_BRT)
    target_link_libraries(sht_lib PUBLIC brtlibrary)
    message(STATUS "BRTLibrary found — BRT binaural rendering enabled")
else()
    message(STATUS "BRTLibrary not found in extern/brtlibrary/ — using fallback Ambisonics renderer")
endif()

target_link_libraries(sht_lib
    PUBLIC
        Eigen3::Eigen
        nlohmann_json::nlohmann_json
)

if(FFTW3_LIBRARY)
    target_link_libraries(sht_lib PRIVATE ${FFTW3_LIBRARY})
endif()

# Platform sockets
if(WIN32)
    target_link_libraries(sht_lib PUBLIC ws2_32 setupapi mmdevapi ole32 uuid avrt user32 advapi32)
endif()

# Compiler warnings and optimizations
target_compile_options(sht_lib PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:
        -Wall -Wextra -Wpedantic -Wshadow
        -fno-strict-aliasing
    >
    $<$<AND:$<CXX_COMPILER_ID:GNU,Clang,AppleClang>,$<BOOL:${SHT_NATIVE_OPTIMIZATIONS}>>:
        -march=native -O3
    >
    $<$<AND:$<CXX_COMPILER_ID:GNU,Clang,AppleClang>,$<NOT:$<BOOL:${SHT_NATIVE_OPTIMIZATIONS}>>>:
        -march=x86-64-v2 -O2
    >
    $<$<CXX_COMPILER_ID:MSVC>:
        /W4
    >
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<BOOL:${SHT_NATIVE_OPTIMIZATIONS}>>:
        /arch:AVX2
    >
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Release>>:/O2>
)

# ─────────────────────────────────────────────────────────────────────────────
# Main executable (Qt QML GUI)
# ─────────────────────────────────────────────────────────────────────────────
if(SHT_BUILD_GUI)

if(WIN32)
    qt_add_executable(sht WIN32 src/main.cpp
        src/ui/QtQmlAppShell.cpp
        src/ui/AppBridge.cpp
    )
else()
    qt_add_executable(sht src/main.cpp
        src/ui/QtQmlAppShell.cpp
        src/ui/AppBridge.cpp
    )
endif()

set_target_properties(sht PROPERTIES AUTOMOC ON)

qt_policy(SET QTP0001 OLD)
qt_policy(SET QTP0004 OLD)

qt_add_qml_module(sht
    URI SHT
    VERSION 1.0
    RESOURCE_PREFIX "/"
    QML_FILES
        src/ui/qml/MainWindow.qml
        src/ui/qml/ConfigWindow.qml
        src/ui/qml/SetupWizard.qml
        src/ui/qml/SplashOverlay.qml
        src/ui/qml/components/IconButton.qml
        src/ui/qml/components/CustomComboBox.qml
        src/ui/qml/components/CustomTextField.qml
        src/ui/qml/components/CustomSlider.qml
        src/ui/qml/components/SegmentedControl.qml
        src/ui/qml/components/VisualizationCanvas.qml
        src/ui/qml/components/Theme.qml
    RESOURCES
        src/assets/active-icon.png
        src/assets/active-on-icon.png
        src/assets/Settings-icon.png
        src/assets/close-windows.png
        src/assets/close-windows-hover.png
        src/assets/radar-background.png
        src/assets/slide-knob.png
        src/assets/sound\ box.png
)

target_link_libraries(sht
    PRIVATE
        sht_lib
        Qt6::Core
        Qt6::Gui
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
)

if(WIN32)
    target_link_libraries(sht PRIVATE user32 gdi32 imm32 dwmapi)
endif()

target_compile_options(sht PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

if(WIN32)
    target_link_options(sht PRIVATE /ENTRY:mainCRTStartup)
endif()

endif() # SHT_BUILD_GUI

# ─────────────────────────────────────────────────────────────────────────────
# Tests
# ─────────────────────────────────────────────────────────────────────────────
enable_testing()

add_executable(orientation_tests tests/orientation_tests.cpp)

target_link_libraries(orientation_tests
    PRIVATE
        sht_lib
)

add_test(NAME orientation_tests COMMAND orientation_tests)

add_executable(startup_tests tests/startup_tests.cpp)
target_link_libraries(startup_tests
    PRIVATE
        sht_lib
)
add_test(NAME startup_tests COMMAND startup_tests)

add_executable(pipeline_tests tests/pipeline_tests.cpp)
target_link_libraries(pipeline_tests
    PRIVATE
        sht_lib
)
add_test(NAME pipeline_tests COMMAND pipeline_tests)

add_executable(hotkey_tests tests/hotkey_tests.cpp)
target_link_libraries(hotkey_tests
    PRIVATE
        sht_lib
)
add_test(NAME hotkey_tests COMMAND hotkey_tests)

add_executable(brt_tests tests/brt_tests.cpp)
target_link_libraries(brt_tests
    PRIVATE
        sht_lib
)
add_test(NAME brt_tests COMMAND brt_tests)

# ─────────────────────────────────────────────────────────────────────────────
# Install rules
# ─────────────────────────────────────────────────────────────────────────────

# Install the main executable
if(SHT_BUILD_GUI)
    install(TARGETS sht
        RUNTIME DESTINATION bin
    )
endif()

# Install default config file
install(FILES config/config.json
    DESTINATION config
)

# ─────────────────────────────────────────────────────────────────────────────
# CPack — Windows installer packaging
# ─────────────────────────────────────────────────────────────────────────────

set(CPACK_PACKAGE_NAME "SHT")
set(CPACK_PACKAGE_VENDOR "SHT Project")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Sound Head Tracker — spatial audio engine with head tracking")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "SHT")
set(CPACK_PACKAGE_EXECUTABLES "sht;Sound Head Tracker")
set(CPACK_RESOURCE_FILE_README "${CMAKE_SOURCE_DIR}/README.md")

# Output installer naming
set(CPACK_PACKAGE_FILE_NAME "SHT-${PROJECT_VERSION}-win64-setup")

# Windows-specific: NSIS installer generator
if(WIN32)
    set(CPACK_GENERATOR "NSIS")

    # NSIS-specific settings
    set(CPACK_NSIS_DISPLAY_NAME "Sound Head Tracker ${PROJECT_VERSION}")
    set(CPACK_NSIS_PACKAGE_NAME "SHT")
    set(CPACK_NSIS_HELP_LINK "https://github.com/igorgsduarte/sound-header-tracker")
    set(CPACK_NSIS_URL_INFO_ABOUT "https://github.com/igorgsduarte/sound-header-tracker")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH OFF)

    # Start menu shortcuts
    set(CPACK_NSIS_CREATE_ICONS_EXTRA
        "CreateShortCut '$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\Sound Head Tracker.lnk' '$INSTDIR\\\\bin\\\\sht.exe'"
    )
    set(CPACK_NSIS_DELETE_ICONS_EXTRA
        "Delete '$SMPROGRAMS\\\\$STARTMENU_FOLDER\\\\Sound Head Tracker.lnk'"
    )

    # FlexASIO silent installation (MIT license, bundled in installer).
    # FlexASIO-setup.exe should be staged into extern/flexasio/ before running CPack.
    # If not bundled, the installer will display a download link instead.
    if(EXISTS "${CMAKE_SOURCE_DIR}/extern/flexasio/FlexASIO-setup.exe")
        install(FILES "${CMAKE_SOURCE_DIR}/extern/flexasio/FlexASIO-setup.exe"
            DESTINATION tools
        )
        set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS
            "# Install FlexASIO silently (requires admin rights already elevated by NSIS)\n\
            ExecWait '\\\"$INSTDIR\\\\tools\\\\FlexASIO-setup.exe\\\" /S'\n\
            # Write the default FlexASIO config to %APPDATA%\n\
            FileOpen $0 \\\"$APPDATA\\\\FlexASIO.toml\\\" w\n\
            FileWrite $0 '# FlexASIO configuration written by SHT installer$\\r$\\n'\n\
            FileWrite $0 'backend = \\\"Windows WASAPI\\\"$\\r$\\n'\n\
            FileWrite $0 'bufferSizeSamples = 256$\\r$\\n$\\r$\\n'\n\
            FileWrite $0 '[input]$\\r$\\n'\n\
            FileWrite $0 'wasapi.loopback = true$\\r$\\n$\\r$\\n'\n\
            FileWrite $0 '[output]$\\r$\\n'\n\
            FileClose $0"
        )
    else()
        set(CPACK_NSIS_EXTRA_INSTALL_COMMANDS
            "MessageBox MB_OK|MB_ICONINFORMATION \
'FlexASIO not bundled with this installer.$\\r$\\n\
For ultra-low-latency ASIO audio, download FlexASIO from:$\\r$\\n\
https://github.com/dechamps/FlexASIO/releases$\\r$\\n\
Install it then restart SHT.'"
        )
    endif()

    set(CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS
        "# FlexASIO uninstall is optional — user may want to keep it for other apps"
    )
endif()

include(CPack)
