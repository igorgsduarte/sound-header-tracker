# SHT Virtual Audio Driver

Kernel-mode WaveRT audio driver for Windows 10/11.  
Exposes two virtual render endpoints to the system:

| Device | Channels | Use |
|---|---|---|
| **SHT Virtual Input** | 8ch (7.1) | Games write surround audio here; SHT reads via WASAPI loopback |
| **SHT Binaural Out** | 2ch (stereo) | SHT writes binaural audio here; headphone apps read via WASAPI loopback |

---

## Prerequisites

| Requirement | Version |
|---|---|
| Windows Driver Kit (WDK) | 10.0.26100+ (matching your Windows SDK) |
| Visual Studio | 2022 (v17) with "Desktop development with C++" |
| WDK VS Extension | Installed alongside WDK — adds `WindowsKernelModeDriver10.0` toolset |
| Windows SDK | 10.0.22621+ |

**Install order:**
1. Install Visual Studio 2022
2. Install Windows SDK (via VS installer or standalone)
3. Install WDK from: https://learn.microsoft.com/en-us/windows-hardware/drivers/download-the-wdk

---

## Build

```bat
cd driver\SHTVirtualAudio

# Release x64 (for distribution)
build.bat release x64

# Debug x64 (for local testing with test-signing)
build.bat debug x64

# All configs
build.bat all
```

Output directory: `x64\Release\package\` (or `Debug\package\`).

Key output files:
- `shtvaudio.sys` — driver binary
- `SHTVirtualAudio.inf` — installation descriptor
- `shtvaudio.cat` — security catalog (test-signed in Debug, requires EV cert for Release)

---

## Development / Test Signing

To load a test-signed driver on your development machine:

```bat
# Enable test signing (run as Administrator, requires reboot)
bcdedit /set testsigning on

# Reboot, then install:
pnputil /add-driver x64\Debug\package\SHTVirtualAudio.inf /install
```

To disable test signing after development:
```bat
bcdedit /set testsigning off
```

**Driver Verifier** (optional — catches bugs earlier):
```bat
verifier /standard /driver shtvaudio.sys
```

---

## Staging for SHT Installer

After a successful build, run `stage-artifacts.bat` to copy the driver artifacts
to `out\driver\` where CPack/NSIS picks them up:

```bat
cd driver\SHTVirtualAudio
stage-artifacts.bat         # stages Release|x64 by default
stage-artifacts.bat debug   # stages Debug|x64
```

---

## Release Signing

For production distribution, the `.sys` must be signed with an EV code-signing
certificate and submitted for Microsoft WHQL attestation signing:

1. Build Release|x64
2. Sign `shtvaudio.sys` with EV cert (signtool)
3. Submit via Windows Hardware Dev Center (https://partner.microsoft.com/dashboard/hardware)
4. Download and replace the `.cat` file with the WHQL-signed one

Until WHQL signing, end-users must enable test-signing or use the signed-by-Microsoft
attestation path for kernel-mode drivers introduced in Windows 10 1607.

---

## Architecture Notes

- Driver type: **WaveRT miniport** (kernel-mode, WDM/PortCls)
- Both endpoints are **render** devices; loopback capture is via the `KSPIN_WAVE_RENDER2_SINK_LOOPBACK` pin already exposed by the WaveRT render filter
- SHT reads game audio via `PaWasapiStreamInfo` loopback on "SHT Virtual Input"
- SHT writes binaural to "SHT Binaural Out" as a normal render stream
- Hardware ID: `ROOT\SHTVirtualAudio` (software-only, no physical hardware required)
