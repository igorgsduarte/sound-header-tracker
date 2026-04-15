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
  → MotionPredictor (angular velocity + lookahead)
  → shared atomic orientation state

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

Achieved via 64-sample audio buffers, a lock-free RT callback (no mutex, no heap allocation), pre-allocated SIMD-friendly buffers, and motion prediction with a 5–10 ms lookahead.

---

## Quick Start

```bash
# 1. Install dependencies for your OS
make deps

# 2. Build
make build

# 3. Run (edit config/config.json first)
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
│   │   ├── OpenTrackUDP.{h,cpp}      — UDP listener thread
│   │   └── MotionPredictor.{h,cpp}   — angular velocity + prediction
│   ├── dsp/
│   │   ├── SpatialMath.{h,cpp}       — Eigen rotation matrices
│   │   └── Convolution.{h,cpp}       — overlap-save convolution
│   ├── hrtf/
│   │   └── HRTFLoader.{h,cpp}        — CIPIC/SOFA + synthetic fallback
│   ├── pipeline/
│   │   ├── GameModePipeline.{h,cpp}
│   │   └── MusicModePipeline.{h,cpp}
│   ├── ui/                           — presenter layer (MVP, headless)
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
      "input_channels": 8,
      "output_channels": 2
    },
    "tracking": {
      "host": "127.0.0.1",
      "port": 4242,
      "prediction_horizon_ms": 7.0
    },
    "hrtf": {
      "path": ""
    }
  },
  "app": {
    "debug_logging": false
  },
  "profiles": {
    "active_profile_id": "default-games",
    "items": [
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
| `engine.tracking.host` | UDP bind address for the OpenTrack listener. |
| `engine.tracking.port` | UDP port OpenTrack sends orientation packets to. |
| `engine.tracking.prediction_horizon_ms` | Motion prediction lookahead in ms (5–10 typical). |
| `engine.hrtf.path` | Path to a CIPIC directory or SOFA file (empty = synthetic HRTF). |
| `app.debug_logging` | Print orientation and latency diagnostics to stderr. |

Legacy flat configs are accepted and migrated in memory on load.

---

## Running

```bash
# Normal startup
./build/sht config/config.json

# Validate config without opening the audio stream
./build/sht --validate-only config/config.json

# Print the runtime contract
./build/sht --describe-runtime
```

On startup the engine will:

1. Enumerate available audio devices
2. Validate runtime limits and device compatibility
3. Start the OpenTrack UDP listener
4. Open the PortAudio stream
5. Process audio in real-time

Press **Ctrl-C** to shut down cleanly.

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
