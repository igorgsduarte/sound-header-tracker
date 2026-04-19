# Steinberg ASIO SDK

SHT uses the Steinberg ASIO SDK headers to implement ASIO host support.

## How to obtain the SDK

1. Register (free) at https://www.steinberg.net/developers/
2. Download "ASIO SDK 2.3" (or later)
3. Copy the following files from the SDK into this directory:
   - `asio.h`
   - `asiodrvr.h`
   - `asiosys.h`
   - `iasiodrv.h`
   - `asiolist.h` / `asiolist.cpp`

## Why it's not bundled

The Steinberg ASIO SDK license permits developing ASIO host applications but
restricts redistribution of the SDK files themselves. See the SDK license file
for full terms.

## CMake integration

CMakeLists.txt checks for `third_party/asio-sdk/asio.h`. When found:
- `SHT_HAS_ASIO` compile definition is added
- `ASIOBackend` is compiled into `sht_lib`
- The UI device selector shows ASIO devices alongside WASAPI devices

When not found the build succeeds with WASAPI-only support.
