# SHT — Sound Head Tracker: Copilot Instructions

## Project Overview

SHT is a real-time spatial audio engine (C++20). It captures 7.1 surround audio, converts it to first-order Ambisonics, rotates the sound field based on head orientation from OpenTrack (UDP), and renders binaural stereo via HRTF convolution. Target latency: 2-5 ms end-to-end.

## Build & Test

**Windows (Visual Studio CMake — `out\build\x64-Debug`):**
```powershell
# Build
cmd /c "call \"C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat\" -arch=x64 -host_arch=x64 >nul && cmake --build out\build\x64-Debug --config Debug --parallel"

# All tests
ctest --test-dir out\build\x64-Debug -C Debug --output-on-failure

# Single test binary
.\out\build\x64-Debug\orientation_tests.exe
.\out\build\x64-Debug\startup_tests.exe
```

**Linux / macOS:**
```bash
make build        # Release
make build-debug  # Debug
make test         # Build + run all tests
```

Optional CMake flags: `-DSHT_NATIVE_OPTIMIZATIONS=ON` (enables `-march=native`/`/arch:AVX2`). FFTW3 is auto-detected; without it, convolution falls back to time-domain.

## Architecture

Two concurrent threads, coordinated lock-free:

```
[OpenTrackUDP thread]   UDP "yaw,pitch,roll" -> std::atomic<Orientation>
                                                      |
[PortAudio RT callback] 7.1 input -> Ambisonics (encode+rotate) -> BinauralRenderer (HRTF) -> stereo out
```

**Source layers:**
- `src/app/` - Config (nlohmann/json), ProfileStore, RuntimeContract, bootstrap, mode validators
- `src/audio/` - `AudioEngine` (RT callback), `Ambisonics` (7.1->B-format+rotation), `BinauralRenderer` (HRTF convolution->stereo)
- `src/tracking/` - `OpenTrackUDP` (dedicated UDP thread, lock-free atomic store)
- `src/dsp/` - `SpatialMath` (Eigen rotation matrices), `Convolution` (overlap-save)
- `src/hrtf/` - `HRTFLoader` (CIPIC CSV; SOFA stub falls back to synthetic)
- `src/pipeline/` - `GameModePipeline` (7.1 binaural), `MusicModePipeline` (stereo binaural)
- `src/ui/` - MVP presenters + three shell backends: `QtQmlAppShell` (production Qt6/QML), `ImGuiAppShell`, `Win32AppShell`. `AppBridge` connects presenters to any shell.
- `src/util/` - `Orientation.h`, `LockFreeQueue.h` (SPSC ring buffer), `Timer.h`

**App state machine** (`AppStateMachine`): `Splash -> Validating -> Dashboard` (or `GuidedSetup` / `SafeMode` on failure).

The `sht_lib` static library contains all engine/DSP code and is linked by both the main executable and the test binaries.

## Key Conventions

### Naming & Files
- All code lives in the `sht` namespace.
- Headers use `#pragma once` (no include guards).
- File pairs are `*.h` / `*.cpp` (not `.hpp`).
- Member variables: trailing underscore — `stream_`, `tracker_`, `running_`.
- Constants: `k`-prefixed camelCase — `kMaxBlockSize`, `kAmbiChannels`.

### Formatting
`.clang-format` enforces LLVM style: 4-space indent, 100-char column limit, braces attached, project headers (`"..."`) before system headers (`<...>`).

### Orientation Units
`Orientation` stores **degrees**. OpenTrack UDP, `AudioEngine`, and `Ambisonics` all operate in degrees. Call `Orientation::degreesToRadians()` only when feeding values to trig functions. `fromDegrees()` is `[[deprecated]]` — use `degreesToRadians()` instead.

### Ambisonics Rotation Convention
`SpatialMath::ambisonicsRotationMatrix()` applies **`R3.transpose()`** (the inverse rotation) to the B-format XYZ channels. This counter-rotates the sound field against the listener's head movement, keeping all sound sources anchored in world space. For an orthogonal matrix, `R^-1 = R^T`. Example: listener yaw = +90° (head left) → front source (X=1) appears at Y=-1 (listener's right).

### Real-Time Callback Constraints (`AudioEngine::onAudio`)
- No heap allocation
- No mutex
- No blocking I/O

All DSP objects (`Ambisonics`, `BinauralRenderer`) and scratch buffers are pre-allocated as members of `AudioEngine`. Hard limit: **512 samples** per block.

### Lock-Free Sharing
`OpenTrackUDP` writes orientation to `std::atomic` fields (generation counter pattern). `AudioEngine` reads with `memory_order_acquire`. No mutex in the audio hot path.

### Test Framework
Custom macro-based (no GTest/Catch2). Each test file defines `EXPECT_TRUE`, `EXPECT_NEAR`, `EXPECT_FALSE` macros and tracks counts in `gTestsPassed`/`gTestsFailed`. `main()` returns the failure count.

### Config
`config/config.json`, schema version 2, parsed with nlohmann/json. Missing file and parse errors are non-fatal (defaults apply). Hard constraints: `buffer_size` <= 512; output is always 2 channels regardless of `output_channels` in the JSON.

### UI / Presenter Pattern
Presenters (`DashboardPresenter`, `SetupWizardPresenter`, etc.) are toolkit-agnostic and owned by `AppController`. They access the engine via `AppServices` and communicate back to the shell via `AppBridge`. QML files in `src/ui/qml/` are compiled into the binary by `qt_add_qml_module`.

### Known Gaps (do not paper over)
- SOFA loading is a stub — always falls back to synthetic HRTF.
- `tracker_host` config field is logged but the socket binds to `INADDR_ANY`.
- `output_channels` in JSON is ignored; output is hardcoded to 2 channels.
- `AudioConfig::exclusiveOutput` defaults to `true` across all config layers (`EngineConfig`, `AudioRoutingProfile`, `AudioConfig`). If the hardware rejects exclusive mode, the engine auto-falls back to shared mode with a log warning. The toggle is exposed via `AppBridge::exclusiveOutput` and the ConfigWindow "WASAPI Exclusive Mode" switch.
