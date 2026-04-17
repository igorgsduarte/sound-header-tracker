# SHT — Sound Head Tracker

A high-performance, head-tracked spatial audio engine for sim racing (e.g. iRacing) on triple-monitor setups.

Replicates VR-style spatial audio **without moving the camera**: when the user rotates their head, the entire sound field rotates in the opposite direction, keeping all sound sources anchored in world space.

---

## How It Works

```
HEAD TRACKING PIPELINE
  OpenTrack
  → UDP packets (yaw, pitch, roll)
  → OpenTrackUDP listener thread
  → shared atomic orientation state (lock-free)

AUDIO PIPELINE
  Simulator 7.1 audio output
  → virtual audio device (VB-Audio Cable / ASIO input)
  → AudioEngine (PortAudio RT callback)
  → Ambisonics (7.1 → 1st-order B-format + rotation)
  → BinauralRenderer (B-format → stereo HRTF)
  → headphones (stereo output)
```

| Head movement | Sound field rotation          |
|---------------|-------------------------------|
| Turn left     | Rotates **right**             |
| Turn right    | Rotates **left**              |
| Look up       | Rotates **down**              |
| Look down     | Rotates **up**                |

---

## Latency Budget

| Stage          | Target     |
|----------------|------------|
| Tracking       | < 1 ms     |
| Audio buffer   | ≈ 1–2 ms   |
| DSP processing | < 1 ms     |
| **Total**      | **2–5 ms** |

Achieved via 64-sample audio buffers, a lock-free RT callback (no mutex, no heap allocation), pre-allocated SIMD-friendly buffers, and direct real-time orientation reading from OpenTrack UDP.

---

## Quick Start

```bash
# 1. Install dependencies for your OS
make deps

# 2. Build
make build

# 3. Launch the graphical app
make run
```

For all available targets:

```bash
make help
```

---

## Dependencies

| Library            | Purpose                   | Required |
|--------------------|---------------------------|----------|
| **PortAudio**      | Cross-platform audio I/O  | ✅        |
| **Eigen 3**        | Matrix math for rotations | ✅        |
| **nlohmann/json**  | Config file parsing       | ✅        |
| FFTW3              | Optimised FFT convolution | Optional |
| libsndfile         | Audio file I/O (testing)  | Optional |
| libmysofa          | SOFA HRTF file loading    | Optional |

### Ubuntu / Debian

```bash
sudo apt-get install -y \
    build-essential cmake pkg-config \
    libeigen3-dev \
    libportaudio2 portaudio19-dev \
    nlohmann-json3-dev \
    libfftw3-dev libsndfile1-dev
```

### macOS (Homebrew)

```bash
brew install cmake eigen portaudio nlohmann-json fftw libsndfile pkg-config
```

### Windows (vcpkg)

```powershell
git clone https://github.com/microsoft/vcpkg
cd vcpkg && bootstrap-vcpkg.bat
vcpkg install eigen3 portaudio nlohmann-json fftw3 libsndfile
```

Then build with:

```powershell
cmake -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

---

## Build

```bash
make build          # Release build
make build-debug    # Debug build with symbols
make test           # Build + run unit tests
make run            # Launch the graphical shell
make clean          # Remove build directory
```

Or manually:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cd build && ctest --output-on-failure
```

### Windows (Visual Studio CMake)

The project is configured for the Visual Studio CMake layout at `out\build\x64-Debug`.

```powershell
# Build (Debug)
cmd /c "call ""C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat"" -arch=x64 -host_arch=x64 >nul && cmake --build out\build\x64-Debug --config Debug --parallel"

# Run all tests
ctest --test-dir out\build\x64-Debug -C Debug --output-on-failure

# Run individual test binaries
.\out\build\x64-Debug\orientation_tests.exe
.\out\build\x64-Debug\startup_tests.exe
```

### Optional CMake flags

| Flag | Default | Effect |
|------|---------|--------|
| `-DSHT_NATIVE_OPTIMIZATIONS=ON` | OFF | Enables `-march=native` / `/arch:AVX2` for local dev builds |

---

## Windows Installer Packaging

Build a Windows installer (`.exe`) using NSIS:

### Prerequisites

1. Install [NSIS](https://nsis.sourceforge.io/Download) (Nullsoft Scriptable Install System)
2. Ensure NSIS is in your system PATH

### Build the installer

```powershell
# Using vcpkg (recommended)
make package-windows-installer VCPKG_TOOLCHAIN=<vcpkg>/scripts/buildsystems/vcpkg.cmake

# Or set VCPKG_ROOT environment variable
set VCPKG_ROOT=C:\path\to\vcpkg
make package-windows-installer
```

The installer will be created at:
```
build/SHT-1.0.0-win64-setup.exe
```

### What's included

The installer packages:
- `sht.exe` — the main application
- `config/config.json` — default configuration file

### Manual packaging

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
cd build
cpack -G NSIS -C Release
```

---

## Project Structure

```
sound-header-tracker/
├── CMakeLists.txt
├── Makefile
├── config/
│   └── config.json                   — default configuration (schema v2)
├── extern/
│   ├── imgui/                        — Dear ImGui (Win32+OpenGL3 backend)
│   └── implot/                       — ImPlot for ImGui
├── driver/
│   └── SHTVirtualAudio/              — virtual audio kernel driver source
├── src/
│   ├── main.cpp                      — Qt6 entry point + AppBridge bootstrap
│   ├── assets/                       — UI icons and images compiled into binary
│   ├── app/                          — application services layer
│   │   ├── Bootstrap.{h,cpp}         — runBootstrap() — init sequence
│   │   ├── Config.{h,cpp}            — AppConfig, schema v2, legacy migration
│   │   ├── AppServices.h             — IAppServices interface (GUI contract)
│   │   ├── RuntimeContract.{h,cpp}   — declarative runtime requirement inventory
│   │   ├── DependencyValidator.{h,cpp} — startup checks per OperatingMode
│   │   ├── ModeCapabilities.{h,cpp}  — ModeRequirements per mode
│   │   ├── ProfileStore.{h,cpp}      — profile load/save/list
│   │   ├── PresetCatalog.{h,cpp}     — built-in preset catalog per mode/game
│   │   ├── DriverManager.{h,cpp}     — SHTVirtualAudio.sys install state query
│   │   ├── GameModeReadiness.{h,cpp} — Games mode readiness checks
│   │   ├── GameOnboarding.{h,cpp}    — per-game onboarding guides
│   │   ├── VirtualDeviceValidator.{h,cpp}
│   │   ├── MusicModeValidator.{h,cpp}
│   │   ├── ProfileModel.h            — AppProfile, AudioRoutingProfile, TrackerProfile
│   │   └── OperatingMode.h           — Games / Music enum
│   ├── audio/                        — PortAudio stream + RT callback
│   │   ├── AudioEngine.{h,cpp}
│   │   ├── Ambisonics.{h,cpp}        — 7.1 → B-format + rotation
│   │   ├── BinauralRenderer.{h,cpp}  — B-format → stereo HRTF
│   │   ├── DeviceManager.{h,cpp}
│   │   └── PortAudioContext.{h,cpp}  — single Pa_Initialize/Pa_Terminate owner
│   ├── tracking/
│   │   └── OpenTrackUDP.{h,cpp}      — UDP listener thread (lock-free atomic)
│   ├── dsp/
│   │   ├── SpatialMath.{h,cpp}       — Eigen rotation matrices
│   │   └── Convolution.{h,cpp}       — overlap-save convolution
│   ├── hrtf/
│   │   └── HRTFLoader.{h,cpp}        — CIPIC/SOFA + synthetic fallback
│   ├── pipeline/
│   │   ├── IPipeline.h               — pipeline interface
│   │   ├── GameModePipeline.{h,cpp}  — 7.1 binaural + tracking
│   │   └── MusicModePipeline.{h,cpp} — stereo binaural, optional tracking
│   ├── ui/
│   │   ├── AppBridge.{h,cpp}         — QObject bridge C++ ↔ QML
│   │   ├── AppController.{h,cpp}     — IAppServices implementation
│   │   ├── AppStateMachine.{h,cpp}   — Splash→Validating→Dashboard/SafeMode
│   │   ├── QtQmlAppShell.{h,cpp}     — production Qt6/QML shell
│   │   ├── ImGuiAppShell.{h,cpp}     — alternative Dear ImGui shell
│   │   ├── Win32AppShell.{h,cpp}     — alternative Win32 shell
│   │   ├── SpatialRadarViewModel.h   — radar view model (up to 16 sources)
│   │   ├── DashboardPresenter.{h,cpp}
│   │   ├── SplashPresenter.{h,cpp}
│   │   ├── SetupWizardPresenter.{h,cpp}
│   │   ├── SettingsPresenter.{h,cpp}
│   │   ├── DevicePickerPresenter.{h,cpp}
│   │   ├── MusicModePresenter.{h,cpp}
│   │   ├── TrackingConfigPresenter.{h,cpp}
│   │   ├── SessionPreflightPresenter.{h,cpp}
│   │   ├── design/                   — shared widgets and theme
│   │   ├── screens/                  — ImGui screen implementations
│   │   └── qml/
│   │       ├── MainWindow.qml        — main window: power, mode, radar, status
│   │       ├── ConfigWindow.qml      — settings slide-in panel
│   │       ├── SetupWizard.qml       — 5-step onboarding wizard
│   │       └── components/           — IconButton, CustomComboBox, etc.
│   └── util/
│       ├── LockFreeQueue.h           — SPSC ring buffer
│       ├── Orientation.h             — yaw/pitch/roll struct (degrees)
│       └── Timer.h                   — high-res latency timer
└── tests/
    ├── orientation_tests.cpp         — DSP / math unit tests
    └── startup_tests.cpp             — app layer / presenter / state machine tests
```

---

## Configuration

Edit `config/config.json` before running:

```json
{
  "schema_version": 2,
  "engine": {
    "audio": {
      "sample_rate": 48000,
      "buffer_size": 64,
      "input_device": -1,
      "output_device": -1,
      "input_channels": 1,
      "output_channels": 2
    },
    "tracking": {
      "host": "127.0.0.1",
      "port": 4242
    },
    "hrtf": {
      "path": ""
    }
  },
  "app": {
    "debug_logging": false,
    "windows": {
      "preferred_gui_stack": "qt6-widgets"
    }
  },
  "profiles": {
    "active_profile_id": "default-music",
    "items": [
      {
        "id": "default-music",
        "name": "Default Music",
        "mode": "music",
        "tracking_enabled": false
      },
      {
        "id": "default-games",
        "name": "Default Games",
        "mode": "games",
        "tracking_enabled": true
      }
    ]
  }
}
```

| Key | Description |
|-----|-------------|
| `engine.audio.sample_rate` | Sample rate in Hz. |
| `engine.audio.buffer_size` | Buffer size in samples (`1..512`; 64 recommended). |
| `engine.audio.input_device` | PortAudio input device index (`-1` = default). |
| `engine.audio.output_device` | PortAudio output device index (`-1` = default). |
| `engine.audio.input_channels` | Input channel count. Use `1` or `2` for Music mode on typical devices; Games mode requires `8` (7.1 input). |
| `engine.tracking.host` | UDP bind address for the OpenTrack listener. |
| `engine.tracking.port` | UDP port OpenTrack sends orientation packets to. |
| `engine.hrtf.path` | Path to a CIPIC directory or SOFA file (empty = synthetic HRTF). |
| `app.debug_logging` | Print orientation and latency diagnostics to stderr. |
| `app.windows.preferred_gui_stack` | Advanced/prepared metadata for the Windows GUI stack selection. |
| `profiles.active_profile_id` | ID of the profile selected on startup. |
| `profiles.items[].id` | Stable identifier of a saved profile. |
| `profiles.items[].name` | User-facing profile name. |
| `profiles.items[].mode` | Profile mode: `music` or `games`. |
| `profiles.items[].tracking_enabled` | Enables tracking for that profile. |

Legacy flat configs are accepted and migrated in memory on load.

---

## User-adjustable settings

SHT currently exposes user-manipulable settings in two places: the main graphical shell and `config/config.json`.

### Settings available in the current GUI

| Surface | Setting | Effect |
|-----|-----|-------------|
| Guided Setup | **Input device** | Selects the capture device used as the app input. |
| Guided Setup | **Output device** | Selects the playback device used for headphones/speakers. |
| Guided Setup | **Tracker host** | Sets the OpenTrack UDP host used by the active configuration. |
| Guided Setup | **Tracker port** | Sets the OpenTrack UDP port used by the active configuration. |
| Guided Setup | **HRTF path** | Points to a custom CIPIC/SOFA asset; empty keeps the built-in synthetic fallback. |
| Guided Setup | **Tracking enabled** | Persists whether the active profile should use head tracking. |
| Dashboard | **Start audio / Stop audio** | Turns the processing pipeline on or off for the active profile. |
| Dashboard | **Run validation** | Re-runs startup validation using the current config and devices. |
| Dashboard | **Guided setup** | Reopens the setup flow to change persisted startup settings. |
| Safe Mode | **Retry** | Re-runs bootstrap after the user fixes the environment or config. |

### Persisted settings in `config/config.json`

| Key | Type / Typical values | What the user changes |
|-----|-----|-------------|
| `schema_version` | `2` | Config schema marker. Treat as technical metadata; only change during schema migration. |
| `engine.audio.sample_rate` | `22050`, `44100`, `48000`, `88200`, `96000` | Audio sample rate used by the pipeline. |
| `engine.audio.buffer_size` | `16..512` (`64` recommended) | Callback block size / latency tradeoff. |
| `engine.audio.input_device` | device index or `-1` | Input device selection. |
| `engine.audio.output_device` | device index or `-1` | Output device selection. |
| `engine.audio.input_channels` | `1`, `2`, or `8` depending on mode | Expected number of input channels. |
| `engine.audio.output_channels` | usually `2` | Output channel count exposed by the engine. |
| `engine.tracking.host` | e.g. `127.0.0.1` | OpenTrack bind/receive host. |
| `engine.tracking.port` | e.g. `4242` | OpenTrack UDP port. |
| `engine.hrtf.path` | empty or filesystem path | Custom HRTF asset location. |
| `app.debug_logging` | `true` / `false` | Enables diagnostic logging for shell/engine debugging. |
| `app.windows.preferred_gui_stack` | `"qt6-widgets"` | Advanced/prepared Windows UI-stack metadata; not a day-to-day tuning control. |
| `profiles.active_profile_id` | profile ID | Chooses which saved profile becomes active on startup. |
| `profiles.items[].id` | string | Internal identifier for a profile. |
| `profiles.items[].name` | string | Name shown to the user for that profile. |
| `profiles.items[].mode` | `music` or `games` | Defines the operating mode for the profile. |
| `profiles.items[].tracking_enabled` | `true` / `false` | Enables or disables tracking for that saved profile. |

### Presenter-level settings already modeled in code

These settings exist in the presenter layer and are candidates for richer settings screens, but they are **not all wired into the current main window yet**:

| Area | Setting |
|-----|-----|
| Audio routing | Sample rate, buffer size, input channels, output channels, HRTF path |
| Tracking | Enabled, host, port, smoothing factor, sensitivity scale, connection test |
| Music mode | Head-locked toggle, optional tracking, bypass / A-B comparison |
| Games mode | Default preset, preflight-on-start, virtual-device requirement |
| Diagnostics | Debug logging, latency readout, safe-mode tooling |

When documenting or editing configs manually, treat the **GUI table** as the currently exposed product surface and the **JSON table** as the full persisted configuration surface.

---

## Running

```bash
# Normal startup
./build/sht
```

On startup the graphical shell will:

1. Load configuration from `config/config.json` (or defaults if absent)
2. Open the **Setup Wizard** automatically if no device is configured
3. Run dependency validation for the active profile's mode
4. Show the **Dashboard** when all checks pass
5. Start audio processing only after the user presses the ⏻ button

Close the application window to shut down cleanly.

### Operating Modes

| Mode | Input | Tracking | Use case |
|------|-------|----------|----------|
| **Games** | 7.1 surround (8ch) | Required | Sim racing, spatial gaming |
| **Music** | Stereo (2ch) | Optional | Headphone listening with binaural enhancement |

Switch modes via the **Music / Game** toggle at the bottom of the main window.

### Spatial Radar

The main window displays a real-time spatial radar showing:
- Head orientation (yaw/pitch) from OpenTrack
- Active sound source positions around the listener
- Tracker connection status (green = data arriving, yellow = waiting, grey = stopped)

The radar updates at ~20 Hz without affecting audio processing latency.

### Profiles

SHT maintains separate profiles for Music and Games modes. Each profile stores:
- Input/output device selection
- Sample rate and buffer size
- Tracker host/port and enabled state
- Active preset ID

Profiles are persisted to `config/config.json` and restored on next launch.

---

## OpenTrack Setup

1. Install [OpenTrack](https://github.com/opentrack/opentrack)
2. Set output protocol to **UDP over network**
3. Click the wrench icon next to the output:
   - Destination host: `127.0.0.1`
   - Port: `4242`
4. Start tracking in OpenTrack
5. Press ⏻ in SHT to start audio processing
6. Press ⊕ in SHT to enable head tracking

The tracking dot turns **green** when orientation data arrives, **yellow** when the pipeline is running but waiting for data.

> The SHT Setup Wizard (? button) walks you through the full OpenTrack configuration step by step.

---

## Virtual Audio Device (Windows)

SHT needs to capture the game's audio output. Use one of these options:

### Option A — SHT Virtual Audio Driver (recommended, included in installer)

The Windows installer automatically installs `SHTVirtualAudio.sys`, which creates two dedicated endpoints:

- **SHT Virtual Input** (8ch 7.1) — set your game's audio output here
- **SHT Binaural Out** (2ch stereo) — SHT writes processed audio here

These devices appear automatically in Windows Sound after installation.

### Option B — VB-Audio Hi-Fi Cable (free, manual install)

1. Download and install [VB-Audio Hi-Fi Cable & ASIO Bridge](https://vb-audio.com/Cable/index.htm)
2. Restart the PC when prompted
3. "HiFi Cable Output" (8-ch input device) will appear in Windows Sound
4. Set your game's audio output to "HiFi Cable Input"
5. Set SHT's input device to "HiFi Cable Output" in Settings (⚙)

### Option C — Voicemeeter Banana (free, more flexible)

1. Download and install [Voicemeeter Banana](https://vb-audio.com/Voicemeeter/banana.htm)
2. Restart the PC to activate virtual VAIO devices
3. Use "Voicemeeter Output" as the SHT input device

### Common settings

Set `input_device` in `config.json` (or via Settings ⚙) to the virtual cable index. For lowest latency, use an ASIO device (Voicemeeter ASIO or ASIO4ALL).

---

## Architecture Overview

```
┌──────────────────────────────────────────────────────────┐
│  Qt6/QML Shell                                           │
│  MainWindow · ConfigWindow · SetupWizard · Components    │
├──────────────────────────────────────────────────────────┤
│  AppBridge (QObject)  ←→  AppController (IAppServices)   │
├──────────────────────────────────────────────────────────┤
│  AppStateMachine   ProfileStore   PresetCatalog           │
│  DependencyValidator   DriverManager   ModeCapabilities  │
├──────────────────────────────────────────────────────────┤
│  IPipeline                                               │
│  GameModePipeline (7.1→binaural+tracking)                │
│  MusicModePipeline (stereo→binaural, optional tracking)  │
├──────────────────────────────────────────────────────────┤
│  Core Engine  (real-time, lock-free)                     │
│  AudioEngine · Ambisonics · BinauralRenderer             │
│  OpenTrackUDP · HRTFLoader · SpatialMath · Convolution   │
└──────────────────────────────────────────────────────────┘
```

Two concurrent execution contexts:

| Context | Thread | Communication |
|---------|--------|---------------|
| **OpenTrack UDP** | dedicated listener thread | `std::atomic<Orientation>` (lock-free write) |
| **PortAudio RT callback** | audio thread | `memory_order_acquire` read; no mutex |
| **Qt UI** | main thread | `AppBridge` Q_PROPERTYs; radar timer @20 Hz |

---

## Known Limitations

| Area | Status |
|------|--------|
| SOFA HRTF loading | Stub — always falls back to synthetic HRTF |
| FFT convolution | Not active — time-domain fallback used even when FFTW3 is present |
| `tracker_host` config | Logged but not used to restrict UDP bind (always `INADDR_ANY`) |
| `output_channels` config | Parsed but ignored — output is hardcoded to 2 channels |
| Device validation | `validateSelection()` exists but is not called before opening the stream |
| Radar sources | Radar displays head orientation; virtual sound source positions are not yet propagated from the pipeline |
| Mode switch | Switching Music/Game mode requires stopping and restarting audio processing |

---

## License

MIT