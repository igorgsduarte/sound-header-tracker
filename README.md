# Ultra Spatial Audio

A high-performance, head-tracked spatial audio engine for sim racing (iRacing) using triple monitors.

Replicates VR-style spatial audio **without moving the camera**: when the user rotates their head, the entire sound field rotates relative to the listener, keeping sound sources anchored in world space.

---

## Architecture

```
HEAD TRACKING PIPELINE
  OpenTrack
  → UDP packets (yaw, pitch, roll)
  → tracking thread (OpenTrackUDP)
  → orientation filter + motion prediction (MotionPredictor)
  → shared atomic orientation state

AUDIO PIPELINE
  iRacing 7.1 audio output
  → virtual audio device (VB-Audio Cable / ASIO input)
  → spatial audio engine (AudioEngine)
  → ambisonics transform (Ambisonics)
  → binaural renderer (BinauralRenderer)
  → headphones (stereo output)
```

---

## Latency Goals

| Stage                | Target    |
|----------------------|-----------|
| Tracking             | < 1 ms    |
| Audio buffer         | ≈ 1–2 ms  |
| DSP processing       | < 1 ms    |
| **Total**            | **2–5 ms**|

Achieved via:
- 64-sample audio buffers
- Lock-free audio callback (no mutex, no allocation)
- Pre-allocated SIMD-friendly buffers
- Motion prediction (5–10 ms horizon)

---

## Project Structure

```
ultra_spatial_audio/
├── CMakeLists.txt
├── README.md
├── config/
│   └── config.json
├── src/
│   ├── main.cpp
│   ├── audio/
│   │   ├── AudioEngine.{h,cpp}      — PortAudio stream, RT callback
│   │   ├── Ambisonics.{h,cpp}       — 7.1 → B-format + rotation
│   │   ├── BinauralRenderer.{h,cpp} — B-format → stereo HRTF
│   │   └── DeviceManager.{h,cpp}    — device enumeration/selection
│   ├── tracking/
│   │   ├── OpenTrackUDP.{h,cpp}     — UDP listener thread
│   │   └── MotionPredictor.{h,cpp}  — angular velocity + prediction
│   ├── dsp/
│   │   ├── SpatialMath.{h,cpp}      — Eigen rotation matrices
│   │   └── Convolution.{h,cpp}      — overlap-save convolution
│   ├── hrtf/
│   │   └── HRTFLoader.{h,cpp}       — CIPIC/SOFA + synthetic dataset
│   └── util/
│       ├── LockFreeQueue.h           — SPSC ring buffer
│       ├── Orientation.h             — yaw/pitch/roll struct
│       └── Timer.h                   — high-res latency timer
└── tests/
    └── orientation_tests.cpp         — unit tests
```

---

## Dependencies

| Library          | Purpose                      | Required |
|------------------|------------------------------|----------|
| **PortAudio**    | Cross-platform audio I/O     | ✅       |
| **Eigen 3**      | Matrix math for rotations    | ✅       |
| **nlohmann/json**| Config file parsing          | ✅       |
| FFTW3            | Optimised FFT convolution    | Optional |
| libsndfile       | Audio file I/O (testing)     | Optional |
| libmysofa        | SOFA HRTF file loading       | Optional |

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install \
    build-essential cmake \
    libeigen3-dev \
    libportaudio2 portaudio19-dev \
    nlohmann-json3-dev \
    libfftw3-dev          # optional
```

### macOS (Homebrew)

```bash
brew install cmake eigen portaudio nlohmann-json fftw
```

### Windows

Use [vcpkg](https://github.com/microsoft/vcpkg):

```powershell
vcpkg install eigen3 portaudio nlohmann-json fftw3
```

---

## Build

```bash
cd ultra_spatial_audio
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

Run tests:

```bash
ctest --output-on-failure
```

---

## Configuration

Edit `config/config.json`:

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
    "debug_logging": false,
    "windows": {
      "preferred_gui_stack": "qt6-widgets"
    }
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
|---|---|
| `schema_version` | Config schema version used for migrations. |
| `engine.audio.sample_rate` | Audio sample rate (Hz). |
| `engine.audio.buffer_size` | Audio buffer size in samples (`1..512`, 64 recommended for low latency). |
| `engine.audio.input_device` | PortAudio input device index (`-1` = default). |
| `engine.audio.output_device` | PortAudio output device index (`-1` = default). |
| `engine.audio.input_channels` | Number of input channels. Phase 1 keeps this fixed at `8` (7.1). |
| `engine.audio.output_channels` | Number of output channels. Phase 1 makes this explicit and fixed at `2`. |
| `engine.tracking.host` | UDP bind host for the OpenTrack listener (`127.0.0.1` by default). |
| `engine.tracking.port` | UDP port OpenTrack sends orientation packets to. |
| `engine.tracking.prediction_horizon_ms` | Motion prediction lookahead (5–10 ms typical). |
| `engine.hrtf.path` | Path to a CIPIC directory or SOFA file (empty = synthetic HRTF). |
| `app.debug_logging` | Print orientation and latency diagnostics to stderr. |
| `app.windows.preferred_gui_stack` | Windows-first GUI stack decision recorded for the upcoming desktop shell. |
| `profiles.*` | Prepared profile metadata for future GUI/state persistence; not yet used to alter the audio pipeline. |

Legacy flat configs are still accepted and migrated in memory on load.

---

## OpenTrack Setup

1. Install [OpenTrack](https://github.com/opentrack/opentrack)
2. Set output protocol to **UDP over network**
3. Set host: `127.0.0.1`, port: `4242` (matches `tracker_port`)
4. Packet format used: `yaw,pitch,roll` (degrees, comma-separated)

---

## Virtual Audio Device (Windows)

Route iRacing 7.1 audio through a virtual cable:

1. Install [VB-Audio Virtual Cable](https://vb-audio.com/Cable/)
2. Set iRacing audio output to **CABLE Input (VB-Audio)**
3. Set `input_device` in `config.json` to the VB-Audio CABLE index
4. For lowest latency, use an **ASIO** device (Voicemeeter ASIO or ASIO4ALL)

---

## Running

```bash
./ultra_spatial_audio [path/to/config.json]
./ultra_spatial_audio --validate-only [path/to/config.json]
./ultra_spatial_audio --describe-runtime
```

The application will:
1. Enumerate and print available audio devices
2. Validate runtime limits and device compatibility before opening the stream
3. Start OpenTrack UDP listener
4. Open the audio stream
5. Process audio in real-time

Press **Ctrl-C** to shut down cleanly.

## Runtime Contract

Use `--describe-runtime` to print the current bootstrap contract with each field marked as `required`, `optional`, or `prepared`.

## Windows GUI Direction

Phase 1 standardises the Windows-first GUI direction on **Qt 6 Widgets** over a C++ backend. The value is recorded in config and runtime contract metadata now, but no GUI dependency is linked into the core yet.

---

## Head Rotation Behaviour

| Head movement    | Sound field rotation            |
|------------------|---------------------------------|
| Turn left        | Sound field rotates **right**   |
| Turn right       | Sound field rotates **left**    |
| Look up          | Sound field rotates **down**    |
| Look down        | Sound field rotates **up**      |

This preserves the world-space position of all audio sources.

---

## License

MIT
