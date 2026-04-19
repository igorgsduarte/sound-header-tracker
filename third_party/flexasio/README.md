# FlexASIO

FlexASIO is a free, open-source (MIT) universal ASIO driver for Windows that wraps
WASAPI, WDM/KS, and DirectSound. SHT uses it to provide:

- ASIO loopback capture: captures all system audio (games, music apps) without a
  kernel-mode virtual device driver.
- Low-latency binaural render: outputs processed audio directly to physical headphones
  via WASAPI Exclusive or Shared mode.

## Download

Latest release: https://github.com/dechamps/FlexASIO/releases

Download `FlexASIO-x.y.z-setup.exe` and place it in this directory as
`FlexASIO-setup.exe`.

## Bundling in the installer

When `third_party/flexasio/FlexASIO-setup.exe` exists, the NSIS installer will:
1. Check the registry for an existing FlexASIO installation.
2. If absent, silently install FlexASIO: `FlexASIO-setup.exe /S`
3. On uninstall, remove FlexASIO if it was installed by SHT.

## FlexASIO configuration

SHT writes a minimal `FlexASIO.toml` to `%USERPROFILE%\FlexASIO.toml` during the
setup wizard to enable WASAPI loopback capture and select the user's headphone output:

```toml
backend = "Windows WASAPI"
bufferSizeSamples = 512

[input]
# Set by SHT to "<selected output device> [Loopback]"
device = ""

[output]
# Set by SHT setup wizard to the user's selected output device
device = ""
```

## License

FlexASIO is MIT licensed. See https://github.com/dechamps/FlexASIO/blob/master/LICENSE.txt
