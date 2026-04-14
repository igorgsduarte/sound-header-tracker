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
  "sample_rate": 48000,
  "buffer_size": 64,
  "tracker_port": 4242,
  "tracker_host": "127.0.0.1",
  "input_device": -1,
  "output_device": -1,
  "input_channels": 8,
  "prediction_horizon_ms": 7.0,
  "hrtf_path": "",
  "debug_logging": false
}
```

| Key                    | Description                                                        |
|------------------------|--------------------------------------------------------------------|
| `sample_rate`          | Audio sample rate (Hz)                                             |
| `buffer_size`          | Audio buffer size in samples (64 recommended for lowest latency)   |
| `tracker_port`         | UDP port OpenTrack sends orientation packets to                    |
| `input_device`         | PortAudio input device index (-1 = default)                       |
| `output_device`        | PortAudio output device index (-1 = default)                      |
| `input_channels`       | Number of input channels (8 for 7.1)                              |
| `prediction_horizon_ms`| Motion prediction lookahead (5–10 ms)                             |
| `hrtf_path`            | Path to CIPIC directory or SOFA file (empty = synthetic HRTF)     |
| `debug_logging`        | Print orientation and latency diagnostics to stderr               |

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
```

The application will:
1. Enumerate and print available audio devices
2. Start OpenTrack UDP listener
3. Open the audio stream
4. Process audio in real-time

Press **Ctrl-C** to shut down cleanly.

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
