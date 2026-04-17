/*++

Copyright (c) Microsoft Corporation All Rights Reserved

Module Name:

    binauraltoptable.h

Abstract:

    Declaration of topology tables for the SHT Binaural Out endpoint.
--*/

#ifndef _SHTVA_BINAURALTOPTABLE_H_
#define _SHTVA_BINAURALTOPTABLE_H_

//=============================================================================
static
KSDATARANGE BinauralTopoPinDataRangesBridge[] =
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

//=============================================================================
static
PKSDATARANGE BinauralTopoPinDataRangePointersBridge[] =
{
  &BinauralTopoPinDataRangesBridge[0]
};

//=============================================================================
static
PCPIN_DESCRIPTOR BinauralTopoMiniportPins[] =
{
  // KSPIN_TOPO_WAVEOUT_SOURCE
  {
    0,
    0,
    0,                                                  // InstanceCount
    NULL,                                               // AutomationTable
    {                                                   // KsPinDescriptor
      0,                                                // InterfacesCount
      NULL,                                             // Interfaces
      0,                                                // MediumsCount
      NULL,                                             // Mediums
      SIZEOF_ARRAY(BinauralTopoPinDataRangePointersBridge),// DataRangesCount
      BinauralTopoPinDataRangePointersBridge,           // DataRanges
      KSPIN_DATAFLOW_IN,                                // DataFlow
      KSPIN_COMMUNICATION_NONE,                         // Communication
      &KSCATEGORY_AUDIO,                                // Category
      NULL,                                             // Name
      0                                                 // Reserved
    }
  },
  // KSPIN_TOPO_LINEOUT_DEST
  {
    0,
    0,
    0,                                                  // InstanceCount
    NULL,                                               // AutomationTable
    {                                                   // KsPinDescriptor
      0,                                                // InterfacesCount
      NULL,                                             // Interfaces
      0,                                                // MediumsCount
      NULL,                                             // Mediums
      SIZEOF_ARRAY(BinauralTopoPinDataRangePointersBridge),// DataRangesCount
      BinauralTopoPinDataRangePointersBridge,           // DataRanges
      KSPIN_DATAFLOW_OUT,                               // DataFlow
      KSPIN_COMMUNICATION_NONE,                         // Communication
      &KSNODETYPE_HEADPHONES,                           // Category (headphones for binaural)
      NULL,                                             // Name
      0                                                 // Reserved
    }
  }
};

//=============================================================================
static
KSJACK_DESCRIPTION BinauralJackDescBridge =
{
    KSAUDIO_SPEAKER_STEREO,
    JACKDESC_RGB(0x8C,0xB3,0xC9),              // Color spec for blue
    eConnTypeUnknown,
    eGeoLocFront,
    eGenLocPrimaryBox,
    ePortConnIntegratedDevice,
    TRUE
};

// Only return a KSJACK_DESCRIPTION for the physical bridge pin.
static
PKSJACK_DESCRIPTION BinauralJackDescriptions[] =
{
    NULL,
    &BinauralJackDescBridge
};

//=============================================================================
static
PCPROPERTY_ITEM BinauralPropertiesVolume[] =
{
    {
    &KSPROPSETID_Audio,
    KSPROPERTY_AUDIO_VOLUMELEVEL,
    KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_SET | KSPROPERTY_TYPE_BASICSUPPORT,
    PropertyHandler_BinauralTopology
    }
};

DEFINE_PCAUTOMATION_TABLE_PROP(AutomationBinauralVolume, BinauralPropertiesVolume);

//=============================================================================
static
PCPROPERTY_ITEM BinauralPropertiesMute[] =
{
  {
    &KSPROPSETID_Audio,
    KSPROPERTY_AUDIO_MUTE,
    KSPROPERTY_TYPE_GET | KSPROPERTY_TYPE_SET | KSPROPERTY_TYPE_BASICSUPPORT,
    PropertyHandler_BinauralTopology
  }
};

DEFINE_PCAUTOMATION_TABLE_PROP(AutomationBinauralMute, BinauralPropertiesMute);

//=============================================================================
static
PCNODE_DESCRIPTOR BinauralTopologyNodes[] =
{
    // KSNODE_TOPO_VOLUME
    {
      0,                              // Flags
      &AutomationBinauralVolume,      // AutomationTable
      &KSNODETYPE_VOLUME,             // Type
      &KSAUDFNAME_MASTER_VOLUME       // Name
    },
    // KSNODE_TOPO_MUTE
    {
      0,                              // Flags
      &AutomationBinauralMute,        // AutomationTable
      &KSNODETYPE_MUTE,               // Type
      &KSAUDFNAME_MASTER_MUTE         // Name
    }
};

C_ASSERT(KSNODE_TOPO_VOLUME == 0);
C_ASSERT(KSNODE_TOPO_MUTE == 1);

static
PCCONNECTION_DESCRIPTOR BinauralTopoMiniportConnections[] =
{
    //  FromNode,                 FromPin,                    ToNode,                 ToPin
    {   PCFILTER_NODE,            KSPIN_TOPO_WAVEOUT_SOURCE,    KSNODE_TOPO_VOLUME,     1 },
    {   KSNODE_TOPO_VOLUME,       0,                          KSNODE_TOPO_MUTE,       1 },
    {   KSNODE_TOPO_MUTE,         0,                          PCFILTER_NODE,          KSPIN_TOPO_LINEOUT_DEST }
};

//=============================================================================
static
PCPROPERTY_ITEM PropertiesBinauralTopoFilter[] =
{
    {
        &KSPROPSETID_Jack,
        KSPROPERTY_JACK_DESCRIPTION,
        KSPROPERTY_TYPE_GET |
        KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_BinauralTopoFilter
    },
    {
        &KSPROPSETID_Jack,
        KSPROPERTY_JACK_DESCRIPTION2,
        KSPROPERTY_TYPE_GET |
        KSPROPERTY_TYPE_BASICSUPPORT,
        PropertyHandler_BinauralTopoFilter
    }
};

DEFINE_PCAUTOMATION_TABLE_PROP(AutomationBinauralTopoFilter, PropertiesBinauralTopoFilter);

//=============================================================================
static
PCFILTER_DESCRIPTOR BinauralTopoMiniportFilterDescriptor =
{
  0,                                              // Version
  &AutomationBinauralTopoFilter,                  // AutomationTable
  sizeof(PCPIN_DESCRIPTOR),                       // PinSize
  SIZEOF_ARRAY(BinauralTopoMiniportPins),         // PinCount
  BinauralTopoMiniportPins,                       // Pins
  sizeof(PCNODE_DESCRIPTOR),                      // NodeSize
  SIZEOF_ARRAY(BinauralTopologyNodes),            // NodeCount
  BinauralTopologyNodes,                          // Nodes
  SIZEOF_ARRAY(BinauralTopoMiniportConnections),  // ConnectionCount
  BinauralTopoMiniportConnections,                // Connections
  0,                                              // CategoryCount
  NULL                                            // Categories
};

#endif // _SHTVA_BINAURALTOPTABLE_H_
