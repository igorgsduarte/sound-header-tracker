/*++

Copyright (c) Microsoft Corporation All Rights Reserved

Module Name:

    binauralwavtable.h

Abstract:

    Declaration of wave miniport tables for the SHT Binaural Out render endpoint (2ch stereo).
    SHT writes processed binaural audio here; apps (and headphone drivers) read it via
    WASAPI loopback or as a standard render endpoint.
--*/

#ifndef _SHTVA_BINAURALWAVTABLE_H_
#define _SHTVA_BINAURALWAVTABLE_H_

//=============================================================================
// SHT Binaural Out: 2-channel stereo render device.
//
#define BINAURAL_DEVICE_MAX_CHANNELS         2

#define BINAURAL_HOST_MAX_CHANNELS           2

//
// Bits-per-sample range:
//
#define BINAURAL_HOST_MIN_BITS_PER_SAMPLE    16
#define BINAURAL_HOST_MAX_BITS_PER_SAMPLE    32

//
// Sample-rate range:
//
#define BINAURAL_HOST_MIN_SAMPLE_RATE        44100
#define BINAURAL_HOST_MAX_SAMPLE_RATE        192000

//
// Max # of pin instances.
//
#define BINAURAL_MAX_INPUT_SYSTEM_STREAMS    1

//=============================================================================
// Supported device formats for the SHT Binaural Out 2ch host pin.
//
static
KSDATAFORMAT_WAVEFORMATEXTENSIBLE BinauralHostPinSupportedDeviceFormats[] =
{
    //-------------------------------------------------
    // 0) 32-bit IEEE Float, Stereo, 48 kHz
    //    Primary binaural output format.
    //-------------------------------------------------
    {
        {
            sizeof(KSDATAFORMAT_WAVEFORMATEXTENSIBLE),
            0,
            0,
            0,
            STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_IEEE_FLOAT),
            STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX)
        },
        {
            {
                WAVE_FORMAT_EXTENSIBLE,
                2,                                       // nChannels
                48000,                                   // nSamplesPerSec
                48000 * 2 * 32 / 8,                      // nAvgBytesPerSec
                2 * 32 / 8,                              // nBlockAlign
                32,                                      // wBitsPerSample
                sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX)
            },
            32,                                         // wValidBitsPerSample
            KSAUDIO_SPEAKER_STEREO,                     // dwChannelMask
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_IEEE_FLOAT)
        }
    },

    //-------------------------------------------------
    // 1) 32-bit PCM, Stereo, 48 kHz
    //-------------------------------------------------
    {
        {
            sizeof(KSDATAFORMAT_WAVEFORMATEXTENSIBLE),
            0,
            0,
            0,
            STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM),
            STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX)
        },
        {
            {
                WAVE_FORMAT_EXTENSIBLE,
                2,
                48000,
                48000 * 2 * 32 / 8,
                2 * 32 / 8,
                32,
                sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX)
            },
            32,
            KSAUDIO_SPEAKER_STEREO,
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM)
        }
    },

    //-------------------------------------------------
    // 2) 24-bit PCM, Stereo, 48 kHz
    //-------------------------------------------------
    {
        {
            sizeof(KSDATAFORMAT_WAVEFORMATEXTENSIBLE),
            0,
            0,
            0,
            STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM),
            STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX)
        },
        {
            {
                WAVE_FORMAT_EXTENSIBLE,
                2,
                48000,
                48000 * 2 * 24 / 8,
                2 * 24 / 8,
                24,
                sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX)
            },
            24,
            KSAUDIO_SPEAKER_STEREO,
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM)
        }
    },

    //-------------------------------------------------
    // 3) 16-bit PCM, Stereo, 48 kHz
    //-------------------------------------------------
    {
        {
            sizeof(KSDATAFORMAT_WAVEFORMATEXTENSIBLE),
            0,
            0,
            0,
            STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM),
            STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX)
        },
        {
            {
                WAVE_FORMAT_EXTENSIBLE,
                2,
                48000,
                48000 * 2 * 16 / 8,
                2 * 16 / 8,
                16,
                sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX)
            },
            16,
            KSAUDIO_SPEAKER_STEREO,
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM)
        }
    },

    //-------------------------------------------------
    // 4) 16-bit PCM, Stereo, 44100 Hz
    //-------------------------------------------------
    {
        {
            sizeof(KSDATAFORMAT_WAVEFORMATEXTENSIBLE),
            0,
            0,
            0,
            STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM),
            STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX)
        },
        {
            {
                WAVE_FORMAT_EXTENSIBLE,
                2,
                44100,
                44100 * 2 * 16 / 8,
                2 * 16 / 8,
                16,
                sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX)
            },
            16,
            KSAUDIO_SPEAKER_STEREO,
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM)
        }
    },
};

//
// Supported modes - one entry per format above.
//
static
MODE_AND_DEFAULT_FORMAT BinauralHostPinSupportedDeviceModes[] =
{
    // 0) 32-bit Float, 2ch, 48 kHz (primary binaural output format)
    {
        STATIC_AUDIO_SIGNALPROCESSINGMODE_DEFAULT,
        &BinauralHostPinSupportedDeviceFormats[0].DataFormat
    },
    // 1) 32-bit PCM, 2ch, 48 kHz
    {
        STATIC_AUDIO_SIGNALPROCESSINGMODE_DEFAULT,
        &BinauralHostPinSupportedDeviceFormats[1].DataFormat
    },
    // 2) 24-bit PCM, 2ch, 48 kHz
    {
        STATIC_AUDIO_SIGNALPROCESSINGMODE_DEFAULT,
        &BinauralHostPinSupportedDeviceFormats[2].DataFormat
    },
    // 3) 16-bit PCM, 2ch, 48 kHz
    {
        STATIC_AUDIO_SIGNALPROCESSINGMODE_DEFAULT,
        &BinauralHostPinSupportedDeviceFormats[3].DataFormat
    },
    // 4) 16-bit PCM, 2ch, 44100 Hz
    {
        STATIC_AUDIO_SIGNALPROCESSINGMODE_DEFAULT,
        &BinauralHostPinSupportedDeviceFormats[4].DataFormat
    },
};

// The entries must follow the same order as the filter's pin descriptor array.
static
PIN_DEVICE_FORMATS_AND_MODES BinauralPinDeviceFormatsAndModes[] =
{
    {
        SystemRenderPin,
        BinauralHostPinSupportedDeviceFormats,
        SIZEOF_ARRAY(BinauralHostPinSupportedDeviceFormats),
        BinauralHostPinSupportedDeviceModes,
        SIZEOF_ARRAY(BinauralHostPinSupportedDeviceModes)
    },
    {
        BridgePin,
        NULL,
        0,
        NULL,
        0
    }
};

//=============================================================================
// Data ranges for the streaming pin.
// Two ranges: one for IEEE Float and one for PCM, both covering 2ch stereo.
//
static
KSDATARANGE_AUDIO BinauralPinDataRangesStream[] =
{
    {
        // IEEE Float range
        {
            sizeof(KSDATARANGE_AUDIO),
            KSDATARANGE_ATTRIBUTES,
            0,
            0,
            STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_IEEE_FLOAT),
            STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX)
        },
        2,      // MaximumChannels
        32,     // MinimumBitsPerSample
        32,     // MaximumBitsPerSample
        44100,  // MinimumSampleFrequency
        192000  // MaximumSampleFrequency
    },
    {
        // PCM range
        {
            sizeof(KSDATARANGE_AUDIO),
            KSDATARANGE_ATTRIBUTES,
            0,
            0,
            STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM),
            STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX)
        },
        2,      // MaximumChannels
        16,     // MinimumBitsPerSample
        32,     // MaximumBitsPerSample
        44100,  // MinimumSampleFrequency
        192000  // MaximumSampleFrequency
    }
};

static
PKSDATARANGE BinauralPinDataRangePointersStream[] =
{
    PKSDATARANGE(&BinauralPinDataRangesStream[0]),
    PKSDATARANGE(&BinauralPinDataRangesStream[1]),
    PKSDATARANGE(&PinDataRangeAttributeList),
};

//=============================================================================
// Loopback data ranges — expose the same format range for WASAPI loopback.
//
static
KSDATARANGE_AUDIO BinauralPinDataRangesLoopback[] =
{
    {
        // IEEE Float loopback range
        {
            sizeof(KSDATARANGE_AUDIO),
            0,
            0,
            0,
            STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_IEEE_FLOAT),
            STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX)
        },
        2,      // MaximumChannels
        32,     // MinimumBitsPerSample
        32,     // MaximumBitsPerSample
        44100,  // MinimumSampleFrequency
        192000  // MaximumSampleFrequency
    },
    {
        // PCM loopback range
        {
            sizeof(KSDATARANGE_AUDIO),
            0,
            0,
            0,
            STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
            STATICGUIDOF(KSDATAFORMAT_SUBTYPE_PCM),
            STATICGUIDOF(KSDATAFORMAT_SPECIFIER_WAVEFORMATEX)
        },
        2,      // MaximumChannels
        16,     // MinimumBitsPerSample
        32,     // MaximumBitsPerSample
        44100,  // MinimumSampleFrequency
        192000  // MaximumSampleFrequency
    }
};

static
PKSDATARANGE BinauralPinDataRangePointersLoopback[] =
{
    PKSDATARANGE(&BinauralPinDataRangesLoopback[0]),
    PKSDATARANGE(&BinauralPinDataRangesLoopback[1]),
};

//=============================================================================
static
KSDATARANGE BinauralPinDataRangesBridge[] =
{
    {
        sizeof(KSDATARANGE),
        0,
        0,
        0,
        STATICGUIDOF(KSDATAFORMAT_TYPE_AUDIO),
        STATICGUIDOF(KSDATAFORMAT_SUBTYPE_ANALOG),
        STATICGUIDOF(KSDATAFORMAT_SPECIFIER_NONE)
    }
};

static
PKSDATARANGE BinauralPinDataRangePointersBridge[] =
{
    &BinauralPinDataRangesBridge[0]
};

//=============================================================================
static
PCPIN_DESCRIPTOR BinauralWaveMiniportPins[] =
{
    // Wave Out Streaming Pin (Renderer) KSPIN_WAVE_RENDER3_SINK_SYSTEM
    {
        BINAURAL_MAX_INPUT_SYSTEM_STREAMS,
        BINAURAL_MAX_INPUT_SYSTEM_STREAMS,
        0,
        NULL,        // AutomationTable
        {
            0,
            NULL,
            0,
            NULL,
            SIZEOF_ARRAY(BinauralPinDataRangePointersStream),
            BinauralPinDataRangePointersStream,
            KSPIN_DATAFLOW_IN,
            KSPIN_COMMUNICATION_SINK,
            &KSCATEGORY_AUDIO,
            NULL,
            0
        }
    },
    // Wave Out Bridge Pin (Renderer) KSPIN_WAVE_RENDER3_SOURCE
    {
        0,
        0,
        0,
        NULL,
        {
            0,
            NULL,
            0,
            NULL,
            SIZEOF_ARRAY(BinauralPinDataRangePointersBridge),
            BinauralPinDataRangePointersBridge,
            KSPIN_DATAFLOW_OUT,
            KSPIN_COMMUNICATION_NONE,
            &KSCATEGORY_AUDIO,
            NULL,
            0
        }
    },
};

//=============================================================================
//
//                   ----------------------------
//                   |                          |
//  Host Pin     0-->|                          |--> 1 KSPIN_WAVE_RENDER3_SOURCE
//                   |                          |
//                   ----------------------------
//
static
PCCONNECTION_DESCRIPTOR BinauralWaveMiniportConnections[] =
{
    { PCFILTER_NODE, KSPIN_WAVE_RENDER3_SINK_SYSTEM, PCFILTER_NODE, KSPIN_WAVE_RENDER3_SOURCE }
};

//=============================================================================
static
PCPROPERTY_ITEM PropertiesBinauralWaveFilter[] =
{
    {
        &KSPROPSETID_Pin,
        KSPROPERTY_PIN_PROPOSEDATAFORMAT,
        KSPROPERTY_TYPE_SET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_WaveFilter
    },
    {
        &KSPROPSETID_Pin,
        KSPROPERTY_PIN_PROPOSEDATAFORMAT2,
        KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_WaveFilter
    }
};

DEFINE_PCAUTOMATION_TABLE_PROP(AutomationBinauralWaveFilter, PropertiesBinauralWaveFilter);

//=============================================================================
static
PCFILTER_DESCRIPTOR BinauralWaveMiniportFilterDescriptor =
{
    0,                                              // Version
    &AutomationBinauralWaveFilter,                  // AutomationTable
    sizeof(PCPIN_DESCRIPTOR),                       // PinSize
    SIZEOF_ARRAY(BinauralWaveMiniportPins),         // PinCount
    BinauralWaveMiniportPins,                       // Pins
    sizeof(PCNODE_DESCRIPTOR),                      // NodeSize
    0,                                              // NodeCount
    NULL,                                           // Nodes
    SIZEOF_ARRAY(BinauralWaveMiniportConnections),  // ConnectionCount
    BinauralWaveMiniportConnections,                // Connections
    0,                                              // CategoryCount
    NULL                                            // Categories
};

#endif // _SHTVA_BINAURALWAVTABLE_H_
