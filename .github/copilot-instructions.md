# SHT — Sound Head Tracker: Copilot Instructions

## Project Overview

SHT is a real-time spatial audio engine (C++20). It captures 7.1 surround audio, spatialises each channel through a BRT Library binaural pipeline (SOFA HRTF, UPOLS convolution, near-field attenuation), and rotates the sound field in real time based on head orientation from OpenTrack (UDP), rendering binaural stereo output. Target latency: 2-5 ms end-to-end.

## Build & Test

**Windows (Visual Studio CMake — `out\build\x64-Debug`):**
```powershell
# First-time clone only: fetch BRT Library submodule
git submodule update --init --recursive

# Build
cmd /c "call \"C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat\" -arch=x64 -host_arch=x64 >nul && cmake --build out\build\x64-Debug --config Debug --parallel"

# All tests
ctest --test-dir out\build\x64-Debug -C Debug --output-on-failure

# Single test binary
.\out\build\x64-Debug\orientation_tests.exe
.\out\build\x64-Debug\startup_tests.exe
.\out\build\x64-Debug\hotkey_tests.exe
```

**Linux / macOS:**
```bash
make build        # Release
make build-debug  # Debug
make test         # Build + run all tests
```

Optional CMake flags: `-DSHT_NATIVE_OPTIMIZATIONS=ON` (enables `-march=native`/`/arch:AVX2`). FFTW3 is auto-detected; without it, convolution falls back to time-domain.

CMake automatically defines `SHT_HAS_BRT` when `third_party/brtlibrary` is present. All BRT-specific code is guarded by `#ifdef SHT_HAS_BRT`; the legacy `Ambisonics + BinauralRenderer` path remains as a fallback.

## Architecture

Two concurrent threads, coordinated lock-free:

```
[OpenTrackUDP thread]   UDP "yaw,pitch,roll" -> seqlock atomics (raw + offset)
                                                      |
                                             getOrientation() subtracts zero-offset
                                                      |
[PortAudio RT callback] 7.1 input -> IIR smooth (smoothingFactor_) -> BRTContext (8 SourceModels + ListenerModel HRTF/SOFA + UPOLS + near-field) -> stereo out
```

**Source layers:**
- `src/app/` - Config (nlohmann/json), ProfileStore, RuntimeContract, bootstrap, mode validators, `GlobalHotkeys` (Win32 hotkey loop)
- `src/audio/` - `AudioEngine` (RT callback), `BRTContext` (BRT Library wrapper: 8 SourceModels at fixed 7.1 positions, `CListenerDirectHRTFConvolutionModel`, dynamic orientation via `CQuaternion`, UPOLS convolution, near-field attenuation), `Ambisonics` + `BinauralRenderer` (legacy fallback, used when `SHT_HAS_BRT` is not defined)
- `src/tracking/` - `OpenTrackUDP` (dedicated UDP thread, lock-free atomic store)
- `src/dsp/` - `SpatialMath` (Eigen rotation matrices), `Convolution` (overlap-save)
- `src/hrtf/` - `HRTFLoader` (CIPIC CSV; SOFA loaded via BRT's `CSOFAReader`; synthetic as final fallback)
- `src/pipeline/` - `GameModePipeline` (7.1 binaural), `MusicModePipeline` (stereo binaural)
- `src/ui/` - MVP presenters + three shell backends: `QtQmlAppShell` (production Qt6/QML), `ImGuiAppShell`, `Win32AppShell`. `AppBridge` connects presenters to any shell. `AppBridge` owns and starts `GlobalHotkeys`.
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

`OpenTrackUDP::zero()` can be called from any thread (UI thread safe). It snapshots the current raw orientation and stores it as the zero reference. `getOrientation()` subtracts this offset before returning, so all downstream code sees relative orientation. Offsets are stored as `std::atomic<float>` with `memory_order_release` on write and `memory_order_acquire` on read. The "Centralizar Áudio" button in ConfigWindow triggers `AppBridge::zeroTracker()` → `AppController::zeroTrackerOnPipeline()` → `IPipeline::zeroTracker()`.

### Ambisonics Rotation Convention
`SpatialMath::ambisonicsRotationMatrix()` applies **`R3.transpose()`** (the inverse rotation) to the B-format XYZ channels. This counter-rotates the sound field against the listener's head movement, keeping all sound sources anchored in world space. For an orthogonal matrix, `R^-1 = R^T`. Example: listener yaw = +90° (head left) → front source (X=1) appears at Y=-1 (listener's right).

### Real-Time Callback Constraints (`AudioEngine::onAudio`)
- No heap allocation
- No mutex
- No blocking I/O

All DSP objects (`BRTContext`, `Ambisonics`, `BinauralRenderer`) and scratch buffers are pre-allocated as members of `AudioEngine`. Hard limit: **512 samples** per block. `BRTContext::process()` uses pre-allocated `CMonoBuffer<float>` vectors (inheriting `std::vector`) — no heap allocation in the RT path.

`smoothingFactor_` is an `std::atomic<float>` on both `AudioEngine` and `ASIOBackend`. It is updated in real-time via `AudioEngine::setSmoothingFactor(float)` without stopping the pipeline. The IIR formula applied to each new tracker packet:
```cpp
smoothOrientation_.yaw = raw.yaw * (1.0f - alpha) + smoothOrientation_.yaw * alpha;
// (same for pitch and roll)
```
When `alpha < 0.001f` the raw value is used directly (no smoothing).

### Lock-Free Sharing
`OpenTrackUDP` writes orientation to `std::atomic` fields (generation counter / seqlock pattern). `AudioEngine` reads with `memory_order_acquire`. No mutex in the audio hot path.

The zeroing offset (`yawOffset_`, `pitchOffset_`, `rollOffset_`) is also stored in `std::atomic<float>` fields inside `OpenTrackUDP`. `zero()` stores with `memory_order_release`; `getOrientation()` reads with `memory_order_acquire`.

### Test Framework
Custom macro-based (no GTest/Catch2). Each test file defines `EXPECT_TRUE`, `EXPECT_NEAR`, `EXPECT_FALSE` macros and tracks counts in `gTestsPassed`/`gTestsFailed`. `main()` returns the failure count.

### Config
`config/config.json`, schema version 2, parsed with nlohmann/json. Missing file and parse errors are non-fatal (defaults apply). Hard constraints: `buffer_size` <= 512; output is always 2 channels regardless of `output_channels` in the JSON.

New audio keys added in Fase 4: `itd_enabled` (bool, default `true`) and `hrtf_interpolation` (bool, default `true`). Both live under `engine.audio` in the versioned layout and as flat keys in the legacy layout.

New keys added in Fase 5:
- `engine.tracking.loss_timeout_ms` (double, default `500.0`) — ms without data before smooth return-to-centre begins.
- `engine.tracking.return_to_neutral_ms` (double, default `1500.0`) — duration of the slerp back to neutral.
- `app.minimize_to_tray` (bool, default `true`) — hide to system tray on window close.
- `app.start_with_os` (bool, default `false`) — write/delete `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\SoundHeaderTracker`.
- `app.hotkeys.enabled` (bool, default `true`) — activate Win32 `RegisterHotKey` loop.
- `app.hotkeys.toggle_processing` / `toggle_tracking` / `zero_tracker` (int, VK codes) — default F9/F10/F11 (0x78/0x79/0x7A).

### Global Hotkeys (`GlobalHotkeys`)
`GlobalHotkeys` (`src/app/GlobalHotkeys.h/cpp`) runs a dedicated Win32 message-loop thread:
- `start(HotkeysConfig)` — no-op when `hotkeysEnabled = false`; otherwise spawns a thread, calls `PeekMessage` once to force queue creation, then calls `RegisterHotKey` for each VK + `MOD_CONTROL | MOD_NOREPEAT`.
- `stop()` — posts `WM_QUIT` to the thread (via `threadId_` stored as `std::atomic<uint32_t>`); loop exits within 50 ms via `MsgWaitForMultipleObjectsEx` timeout.
- Callbacks (`onToggleProcessing`, `onToggleTracking`, `onZeroTracker`) are `std::function<void()>`; set before `start()`.
- `AppBridge` sets callbacks using `QMetaObject::invokeMethod` with `Qt::QueuedConnection` to marshal to the Qt event loop.
- IDs: `kIdToggleProcessing=1`, `kIdToggleTracking=2`, `kIdZeroTracker=3`.
- Non-Windows: all methods are no-ops; `isRunning()` always returns false.

### UI / Presenter Pattern
Presenters (`DashboardPresenter`, `SetupWizardPresenter`, etc.) are toolkit-agnostic and owned by `AppController`. They access the engine via `AppServices` and communicate back to the shell via `AppBridge`. QML files in `resources/qml/` are compiled into the binary by `qt_add_qml_module`.

### BRT Library Conventions
`BRTContext` wraps `BRTBase::CBRTManager` with a pimpl pattern. All BRT structural changes (create listener/source, connect, load HRTF) must occur between `BeginSetup()` / `EndSetup()` calls during `initialize()`. The RT path (`process()`) must never call `BeginSetup()`.

8 `BRT::CSingleSourceDSP` instances are created at fixed 7.1 azimuths (FL +30°, FR -30°, C 0°, LFE pass-through, RL +110°, RR -110°, SL +90°, SR -90°) at 0.70 m in BRT Cartesian space (x=front, y=left, z=up). `CQuaternion::FromYawPitchRoll()` takes **radians**. SOFA is loaded by `BRTReaders::CSOFAReader::ReadHRTFFromSofa(path, hrtf, spatialResolution, TEXTRAPOLATION_METHOD)`.

`BRTContext` runtime-toggle API (all no-ops when `SHT_HAS_BRT` is not defined):
- `setNearField(bool)` → `EnableNearFieldEffect()` / `DisableNearFieldEffect()`
- `setITDEnabled(bool)` → `EnableITDSimulation()` / `DisableITDSimulation()`
- `setInterpolationEnabled(bool)` → `EnableInterpolation()` / `DisableInterpolation()`
- `setHeadRadius(float)` → `hrtf->SetHeadRadius(radiusM)` (requires a loaded HRTF)

All four are called from `AudioEngine::open()` after `initialize()` and (if SOFA provided) `loadSOFA()`. They require a pipeline restart to take effect.

### Known Gaps (do not paper over)
- `tracker_host` config field is logged but the socket binds to `INADDR_ANY`.
- `output_channels` in JSON is ignored; output is hardcoded to 2 channels.
- `AudioConfig::exclusiveOutput` defaults to `true` across all config layers (`EngineConfig`, `AudioRoutingProfile`, `AudioConfig`). If the hardware rejects exclusive mode, the engine auto-falls back to shared mode with a log warning. The toggle is exposed via `AppBridge::exclusiveOutput` and the ConfigWindow "WASAPI Exclusive Mode" switch.
- `AudioConfig::nearFieldEnabled` defaults to `true`. Requires pipeline restart. Toggle exposed via `AppBridge::nearFieldEnabled` and the ConfigWindow "Near-Field Attenuation" switch.
- `AudioConfig::headCircumferenceCm` defaults to `57.0f` (→ 0.0907 m radius). Applied as `hrtf->SetHeadRadius()` in `AudioEngine::open()` after `loadSOFA()`. Exposed via `AppBridge::headCircumferenceCm` and the ConfigWindow SpinBox (50–65 cm). Requires pipeline restart.
- `AudioConfig::itdEnabled` defaults to `true`. Maps to `EnableITDSimulation()` / `DisableITDSimulation()`. Exposed via `AppBridge::itdEnabled` and the ConfigWindow "ITD Simulation" switch. Requires pipeline restart.
- `AudioConfig::hrtfInterpolationEnabled` defaults to `true` ("Alta Qualidade"). Maps to `EnableInterpolation()` / `DisableInterpolation()`. **Does NOT switch between UPOLS and IIR** — BRT v3.0.2 always uses UPOLS; this flag controls HRTF measurement interpolation only. Exposed via `AppBridge::hrtfInterpolationEnabled` and the ConfigWindow "Qualidade HRTF" SegmentedControl. Requires pipeline restart.
- `AppController::setStartWithOS` uses `RegSetValueExW`/`RegDeleteValueW` (HKCU, no elevation). Applied immediately when the user toggles the switch in ConfigWindow (inside `saveConfig()` → `applyAppPreferences()`).
- Hotkey VK remapping is JSON-only; the ConfigWindow displays current values but provides no interactive key-capture UI.
- Air Absorption: `CListenerDirectHRTFConvolutionModel` in BRT v3.0.2 does **not** expose an air absorption API. Not implemented.
- BRT v3.0.2 has internal bugs patched in our submodule: `GridsManager.hpp` wrong member names, `LibMySofaLoader.hpp` / `mysofa.h` `const char*` mismatches, `SofaReader.hpp` C++20 `u8string()` return type. Do not upgrade the submodule without re-validating these patches.
