#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// asio_iface.h — Minimal ASIO host interface definitions for SHT
//
// This header reproduces the public ASIO type definitions needed by an ASIO
// host application (not a driver). The types and COM interface specification
// are taken from the Steinberg ASIO SDK 2.3 public documentation.
//
// If you have the official ASIO SDK, you can replace this file with the SDK's
// asio.h + iasiodrv.h + asiosys.h. This header is provided as a fallback so
// the SHT source tree compiles without the SDK installed.
// ─────────────────────────────────────────────────────────────────────────────

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#endif

#include <cstdint>

namespace sht {
namespace asio_iface {

// ── Primitive types ───────────────────────────────────────────────────────────
typedef long         ASIOBool;
typedef double       ASIOSampleRate;
typedef long long    ASIOSamples;
typedef long long    ASIOTimeStamp;
typedef long         ASIOError;

static constexpr ASIOBool  ASIOFalse = 0;
static constexpr ASIOBool  ASIOTrue  = 1;

// ── Sample types ──────────────────────────────────────────────────────────────
typedef long ASIOSampleType;
enum : long {
    ASIOSTInt16MSB      =  0,
    ASIOSTInt24MSB      =  1,
    ASIOSTInt32MSB      =  2,
    ASIOSTFloat32MSB    =  3,
    ASIOSTFloat64MSB    =  4,
    ASIOSTInt32MSB16    =  8,
    ASIOSTInt32MSB18    =  9,
    ASIOSTInt32MSB20    = 10,
    ASIOSTInt32MSB24    = 11,
    ASIOSTInt16LSB      = 16,
    ASIOSTInt24LSB      = 17,
    ASIOSTInt32LSB      = 18,
    ASIOSTFloat32LSB    = 19,  // IEEE 754 32-bit — preferred for SHT
    ASIOSTFloat64LSB    = 20,
    ASIOSTInt32LSB16    = 24,
    ASIOSTInt32LSB18    = 25,
    ASIOSTInt32LSB20    = 26,
    ASIOSTInt32LSB24    = 27,
    ASIOSTLastEntry,
};

// ── Error codes ───────────────────────────────────────────────────────────────
enum : long {
    ASE_OK             =  0,
    ASE_SUCCESS        =  0x3f4847a0,
    ASE_NotPresent     = -1000,
    ASE_HWMalfunction  = -999,
    ASE_InvalidParameter= -998,
    ASE_InvalidMode    = -997,
    ASE_SPNotAdvancing = -996,
    ASE_NoClock        = -995,
    ASE_NoMemory       = -994,
};

// ── Channel info ──────────────────────────────────────────────────────────────
struct ASIOChannelInfo {
    long         channel;
    ASIOBool     isInput;
    ASIOBool     isActive;
    long         channelGroup;
    ASIOSampleType type;
    char         name[32];
};

// ── Buffer info ───────────────────────────────────────────────────────────────
struct ASIOBufferInfo {
    ASIOBool  isInput;        // true = capture channel
    long      channelNum;
    void*     buffers[2];     // double-buffer pointers (set by createBuffers)
};

// ── Time info ─────────────────────────────────────────────────────────────────
struct ASIOTimeInfo {
    double       speed;
    ASIOTimeStamp systemTime;
    ASIOSamples  samplePosition;
    ASIOSampleRate sampleRate;
    unsigned long  flags;
    char         reserved[12];
};

struct ASIOTimeCode {
    double        speed;
    ASIOSamples   timeCodeSamples;
    unsigned long flags;
    char          future[64];
};

struct ASIOTime {
    long          reserved[4];
    ASIOTimeInfo  timeInfo;
    ASIOTimeCode  timeCode;
};

// ── Callbacks (provided by host, called by driver) ────────────────────────────
struct ASIOCallbacks {
    // Called on each buffer switch (hardware interrupt period).
    // directProcess: if ASIOTrue the callback may call ASIOOutputReady() immediately.
    void (*bufferSwitch)(long doubleBufferIndex, ASIOBool directProcess);

    // Driver notifies host that sample rate has changed.
    void (*sampleRateDidChange)(ASIOSampleRate sRate);

    // Generic message channel for driver → host communication.
    long (*asioMessage)(long selector, long value, void* message, double* opt);

    // Extended bufferSwitch with timing information.
    ASIOTime* (*bufferSwitchTimeInfo)(ASIOTime* params, long doubleBufferIndex,
                                      ASIOBool directProcess);
};

// ── asioMessage selectors ─────────────────────────────────────────────────────
enum : long {
    kAsioSelectorSupported         = 1,
    kAsioEngineVersion             = 2,
    kAsioResetRequest              = 3,
    kAsioBufferSizeChange          = 4,
    kAsioResyncRequest             = 5,
    kAsioLatenciesChanged          = 6,
    kAsioSupportsTimeInfo          = 7,
    kAsioSupportsTimeCode          = 8,
    kAsioMMCSE                     = 9,
    kAsioSupportsInputMonitor      = 0x0d,
    kAsioSupportsInputGain         = 0x0e,
    kAsioSupportsInputMeter        = 0x0f,
    kAsioSupportsOutputGain        = 0x10,
    kAsioSupportsOutputMeter       = 0x11,
    kAsioOverload                  = 0x12,
};

// ── IASIO COM interface ───────────────────────────────────────────────────────
// {8D538BD5-3235-11D2-B4C7-00A0C9C7B508}
static constexpr GUID IID_IASIO = {
    0x8D538BD5, 0x3235, 0x11D2,
    {0xB4, 0xC7, 0x00, 0xA0, 0xC9, 0xC7, 0xB5, 0x08}
};

struct IASIO : public IUnknown {
    virtual ASIOBool   init(void* sysHandle) = 0;
    virtual void       getDriverName(char* name) = 0;
    virtual long       getDriverVersion() = 0;
    virtual void       getErrorMessage(char* str) = 0;

    virtual ASIOError  start() = 0;
    virtual ASIOError  stop()  = 0;

    virtual ASIOError  getChannels(long* numInputChannels, long* numOutputChannels) = 0;
    virtual ASIOError  getLatencies(long* inputLatency, long* outputLatency) = 0;
    virtual ASIOError  getBufferSize(long* minSize, long* maxSize,
                                     long* preferredSize, long* granularity) = 0;
    virtual ASIOError  canSampleRate(ASIOSampleRate sampleRate) = 0;
    virtual ASIOError  getSampleRate(ASIOSampleRate* sampleRate) = 0;
    virtual ASIOError  setSampleRate(ASIOSampleRate sampleRate) = 0;

    virtual ASIOError  getClockSources(void* clocks, long* numSources) = 0;
    virtual ASIOError  setClockSource(long reference) = 0;

    virtual ASIOError  getSamplePosition(ASIOSamples* sPos, ASIOTimeStamp* tStamp) = 0;
    virtual ASIOError  getChannelInfo(ASIOChannelInfo* info) = 0;

    virtual ASIOError  createBuffers(ASIOBufferInfo* bufferInfos, long numChannels,
                                     long bufferSize, ASIOCallbacks* callbacks) = 0;
    virtual ASIOError  disposeBuffers() = 0;

    virtual ASIOError  controlPanel() = 0;
    virtual ASIOError  future(long selector, void* opt) = 0;
    virtual ASIOError  outputReady() = 0;
};

} // namespace asio_iface
} // namespace sht
