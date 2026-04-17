/*++

Copyright (c) Microsoft Corporation All Rights Reserved

Module Name:

    minipairs.h

Abstract:

    SHT Virtual Audio local audio endpoint filter definitions.
    Defines two render endpoints:
      - SHT Virtual Input  (8ch 7.1 surround): game writes here, SHT reads via WASAPI loopback
      - SHT Binaural Out   (2ch stereo):        SHT writes binaural here, apps read via WASAPI loopback
--*/

#ifndef _SHTVA_MINIPAIRS_H_
#define _SHTVA_MINIPAIRS_H_

#include "speakertopo.h"
#include "speakertoptable.h"
#include "speakerwavtable.h"

#include "binauraltopo.h"
#include "binauraltoptable.h"
#include "binauralwavtable.h"

NTSTATUS
CreateMiniportWaveRTVirtualAudioDriver
(
    _Out_       PUNKNOWN *,
    _In_        REFCLSID,
    _In_opt_    PUNKNOWN,
    _In_        POOL_FLAGS,
    _In_        PUNKNOWN,
    _In_opt_    PVOID,
    _In_        PENDPOINT_MINIPAIR
);

NTSTATUS
CreateMiniportTopologyVirtualAudioDriver
(
    _Out_       PUNKNOWN *,
    _In_        REFCLSID,
    _In_opt_    PUNKNOWN,
    _In_        POOL_FLAGS,
    _In_        PUNKNOWN,
    _In_opt_    PVOID,
    _In_        PENDPOINT_MINIPAIR
);

//
// Render minipoints.
//

/*********************************************************************
* Topology/Wave bridge connection for SHT Virtual Input (8ch render) *
*                                                                    *
*              +------+                +------+                      *
*              | Wave |                | Topo |                      *
*              |      |                |      |                      *
* System   --->|0    1|--------------->|0    1|---> Line Out         *
*              |      |                |      |                      *
*              +------+                +------+                      *
*********************************************************************/
static
PHYSICALCONNECTIONTABLE ShtVirtualInputTopologyPhysicalConnections[] =
{
    {
        KSPIN_TOPO_WAVEOUT_SOURCE,  // TopologyIn
        KSPIN_WAVE_RENDER3_SOURCE,  // WaveOut
        CONNECTIONTYPE_WAVE_OUTPUT
    }
};

static
ENDPOINT_MINIPAIR ShtVirtualInputMiniports =
{
    eShtVirtualInputDevice,
    L"TopologySpeaker",                 // matches KSNAME_TopologySpeaker in INF
    NULL,                               // optional template name
    CreateMiniportTopologyVirtualAudioDriver,
    &SpeakerTopoMiniportFilterDescriptor,
    0, NULL,                            // Interface properties
    L"WaveSpeaker",                     // matches KSNAME_WaveSpeaker in INF
    NULL,                               // optional template name
    CreateMiniportWaveRTVirtualAudioDriver,
    &SpeakerWaveMiniportFilterDescriptor,
    0, NULL,                            // Interface properties
    SPEAKER_DEVICE_MAX_CHANNELS,
    SpeakerPinDeviceFormatsAndModes,
    SIZEOF_ARRAY(SpeakerPinDeviceFormatsAndModes),
    ShtVirtualInputTopologyPhysicalConnections,
    SIZEOF_ARRAY(ShtVirtualInputTopologyPhysicalConnections),
    ENDPOINT_NO_FLAGS,
};

/*********************************************************************
* Topology/Wave bridge connection for SHT Binaural Out (2ch render) *
*                                                                    *
*              +------+                +------+                      *
*              | Wave |                | Topo |                      *
*              |      |                |      |                      *
* System   --->|0    1|--------------->|0    1|---> Headphones       *
*              |      |                |      |                      *
*              +------+                +------+                      *
*********************************************************************/
static
PHYSICALCONNECTIONTABLE ShtBinauralOutTopologyPhysicalConnections[] =
{
    {
        KSPIN_TOPO_WAVEOUT_SOURCE,  // TopologyIn
        KSPIN_WAVE_RENDER3_SOURCE,  // WaveOut
        CONNECTIONTYPE_WAVE_OUTPUT
    }
};

static
ENDPOINT_MINIPAIR ShtBinauralOutMiniports =
{
    eShtBinauralOutDevice,
    L"TopologyBinauralOut",             // matches KSNAME_TopologyBinauralOut in INF
    NULL,                               // optional template name
    CreateBinauralMiniportTopology,
    &BinauralTopoMiniportFilterDescriptor,
    0, NULL,                            // Interface properties
    L"WaveBinauralOut",                 // matches KSNAME_WaveBinauralOut in INF
    NULL,                               // optional template name
    CreateMiniportWaveRTVirtualAudioDriver,
    &BinauralWaveMiniportFilterDescriptor,
    0, NULL,                            // Interface properties
    BINAURAL_DEVICE_MAX_CHANNELS,
    BinauralPinDeviceFormatsAndModes,
    SIZEOF_ARRAY(BinauralPinDeviceFormatsAndModes),
    ShtBinauralOutTopologyPhysicalConnections,
    SIZEOF_ARRAY(ShtBinauralOutTopologyPhysicalConnections),
    ENDPOINT_NO_FLAGS,
};

//=============================================================================
// Render miniport pairs.
//
static
PENDPOINT_MINIPAIR g_RenderEndpoints[] =
{
    &ShtVirtualInputMiniports,
    &ShtBinauralOutMiniports,
};

#define g_cRenderEndpoints  (SIZEOF_ARRAY(g_RenderEndpoints))

//=============================================================================
// Capture miniport pairs (none for SHT — both endpoints are render).
//
static
PENDPOINT_MINIPAIR g_CaptureEndpoints[] = {};

#define g_cCaptureEndpoints 0

//=============================================================================
// Total miniports = # endpoints * 2 (topology + wave).
//
#define g_MaxMiniports  ((g_cRenderEndpoints + g_cCaptureEndpoints) * 2)

#endif // _SHTVA_MINIPAIRS_H_