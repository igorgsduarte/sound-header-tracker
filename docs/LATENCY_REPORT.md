# LATENCY_REPORT — Manual End-to-End Validation

## Important
This document defines **manual** end-to-end latency validation for SHT.  
It is not an automated benchmark and cannot be fully validated in CI without real audio + tracking hardware.

## Scope
- Path under test: 7.1/stereo capture → DSP (BRT or fallback path) → binaural output.
- Target from README/PRD: **2–5 ms** end-to-end under recommended settings.
- Includes tracker reaction (OpenTrack yaw/pitch/roll) and audio callback timing.

## Prerequisites (hardware-dependent)
1. Windows machine with real playback device (headphones) and stable audio driver.
2. Loopback-capable input path (WASAPI loopback or ASIO/FlexASIO setup).
3. OpenTrack sending UDP orientation to configured `tracker_host:tracker_port`.
4. Profile configured for:
   - sample rate 48 kHz
   - buffer size 64 (or documented alternative)
   - output channels fixed at 2 (project constraint)
5. If testing BRT path: build with `SHT_HAS_BRT` available (`third_party/brtlibrary` present).

## Manual Protocol
1. Build Debug or Release and launch SHT.
2. Select target profile (Games or Music) and confirm devices are valid.
3. Start processing and verify:
   - no dropouts audible,
   - tracker movement updates spatial image,
   - no NaN/Inf or crash symptoms.
4. Collect runtime stats for at least 60 s:
   - `lastCallbackMs` trend,
   - `dropoutCount` (must stay 0 in stable run),
   - pipeline status (`brtAvailable`, `brtActive`, `sofaLoaded`, `hrtfUsingFallback`).
5. Measure end-to-end latency manually (choose one):
   - high-speed video: head motion marker vs audible image shift,
   - impulse/click method with synchronized reference recording.
6. Repeat at least 3 runs per scenario and report min/avg/max.

## Report Template
| Date | Build | Mode | Backend | Buffer | BRT Active | SOFA Loaded | Callback ms (min/avg/max) | Dropouts | E2E Latency ms (min/avg/max) | Notes |
|---|---|---|---|---:|---|---|---|---:|---|---|
| YYYY-MM-DD | Debug/Release | Games/Music | WASAPI/ASIO | 64 | yes/no | yes/no | x / y / z | 0 | a / b / c | free text |

## Current Run Notes (this environment)
- Repository build/tests were executed successfully in `out\build\x64-Debug`.
- Automated coverage confirms status plumbing and BRTContext sanity tests, but:
  - **No real audio hardware characterization was possible here**.
  - **No physical OpenTrack/head-motion measurement was possible here**.
  - Therefore, **no trustworthy manual end-to-end latency number can be claimed from this run**.

### Commands executed here
```powershell
cmd /d /s /c "call ""C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat"" -arch=x64 -host_arch=x64 >nul && cmake --build out\build\x64-Debug --config Debug --parallel"
cmd /d /s /c "call ""C:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat"" -arch=x64 -host_arch=x64 >nul && ""C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe"" --test-dir out\build\x64-Debug -C Debug --output-on-failure"
```

Use the protocol/template above on a hardware-equipped machine to complete final latency sign-off.
