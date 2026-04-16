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
│   └── config.json
├── src/
│   ├── main.cpp
│   ├── app/                          — config, profiles, runtime contract
│   │   ├── Config.{h,cpp}
│   │   ├── ProfileStore.{h,cpp}
│   │   ├── RuntimeContract.{h,cpp}
│   │   └── ...
│   ├── audio/                        — PortAudio stream + RT callback
│   │   ├── AudioEngine.{h,cpp}
│   │   ├── Ambisonics.{h,cpp}        — 7.1 → B-format + rotation
│   │   ├── BinauralRenderer.{h,cpp}  — B-format → stereo HRTF
│   │   └── DeviceManager.{h,cpp}
│   ├── tracking/
│   │   └── OpenTrackUDP.{h,cpp}      — UDP listener thread (lock-free)
│   ├── dsp/
│   │   ├── SpatialMath.{h,cpp}       — Eigen rotation matrices
│   │   └── Convolution.{h,cpp}       — overlap-save convolution
│   ├── hrtf/
│   │   └── HRTFLoader.{h,cpp}        — CIPIC/SOFA + synthetic fallback
│   ├── pipeline/
│   │   ├── GameModePipeline.{h,cpp}
│   │   └── MusicModePipeline.{h,cpp}
│   ├── ui/                           — Win32 shell + presenter layer
│   └── util/
│       ├── LockFreeQueue.h           — SPSC ring buffer
│       ├── Orientation.h             — yaw/pitch/roll struct
│       └── Timer.h                   — high-res latency timer
└── tests/
    └── orientation_tests.cpp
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

1. Enumerate available audio devices
2. Validate runtime limits and device compatibility
3. Open guided setup if blocking issues are found
4. Show the dashboard when the environment is ready
5. Start audio processing only after the user enables it from the GUI

Close the application window to shut down cleanly.

---

## OpenTrack Setup

1. Install [OpenTrack](https://github.com/opentrack/opentrack)
2. Set output protocol to **UDP over network**
3. Host: `127.0.0.1` — Port: `4242`
4. Packet format: `yaw,pitch,roll` (degrees, comma-separated)

---

## Virtual Audio Device (Windows)

Route simulator 7.1 audio through a virtual cable into SHT:

1. Install [VB-Audio Virtual Cable](https://vb-audio.com/Cable/)
2. Set the simulator's audio output to **CABLE Input (VB-Audio)**
3. Set `input_device` in `config.json` to the VB-Audio CABLE index
4. For lowest latency use an **ASIO** device (Voicemeeter ASIO or ASIO4ALL)

---

## License

MIT


os input a serem selecionados devem ser aplicações (só se for possível extrair o audio direto delas) ou sempre deve ser uma saida virtual de audio derada pelo app, 
onde o usuário roteia o áudio do simulador ou o proprio sistema para essa saída virtual.
apenas a saida que podemos configurar é a de fones de ouvido, onde o usuário conecta seus fones ou caixas de som.