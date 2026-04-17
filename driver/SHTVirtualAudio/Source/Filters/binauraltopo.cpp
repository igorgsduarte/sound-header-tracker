/*++

Copyright (c) Microsoft Corporation All Rights Reserved

Module Name:

    binauraltopo.cpp

Abstract:

    Implementation of topology miniport for the SHT Binaural Out endpoint.
--*/

#pragma warning (disable : 4127)

#include "definitions.h"
#include "endpoints.h"
#include "mintopo.h"
#include "binauraltopo.h"
#include "binauraltoptable.h"

// Forward declaration — defined in mintopo.cpp
NTSTATUS
CreateMiniportTopologyVirtualAudioDriver(
    _Out_       PUNKNOWN *,
    _In_        REFCLSID,
    _In_opt_    PUNKNOWN,
    _In_        POOL_FLAGS,
    _In_        PUNKNOWN,
    _In_opt_    PVOID,
    _In_        PENDPOINT_MINIPAIR
);


#pragma code_seg("PAGE")
//=============================================================================
NTSTATUS
PropertyHandler_BinauralTopoFilter
(
    _In_ PPCPROPERTY_REQUEST      PropertyRequest
)
/*++

Routine Description:

  Redirects property request to miniport object

Arguments:

  PropertyRequest -

Return Value:

  NT status code.

--*/
{
    PAGED_CODE();

    ASSERT(PropertyRequest);

    DPF_ENTER(("[PropertyHandler_BinauralTopoFilter]"));

    // PropertryRequest structure is filled by portcls.
    // MajorTarget is a pointer to miniport object for miniports.
    //
    NTSTATUS            ntStatus = STATUS_INVALID_DEVICE_REQUEST;
    PCMiniportTopology  pMiniport = (PCMiniportTopology)PropertyRequest->MajorTarget;

    if (IsEqualGUIDAligned(*PropertyRequest->PropertyItem->Set, KSPROPSETID_Jack))
    {
        if (PropertyRequest->PropertyItem->Id == KSPROPERTY_JACK_DESCRIPTION)
        {
            ntStatus = pMiniport->PropertyHandlerJackDescription(
                PropertyRequest,
                ARRAYSIZE(BinauralJackDescriptions),
                BinauralJackDescriptions
                );
        }
        else if (PropertyRequest->PropertyItem->Id == KSPROPERTY_JACK_DESCRIPTION2)
        {
            ntStatus = pMiniport->PropertyHandlerJackDescription2(
                PropertyRequest,
                ARRAYSIZE(BinauralJackDescriptions),
                BinauralJackDescriptions,
                0 // jack capabilities
                );
        }
    }

    return ntStatus;
} // PropertyHandler_BinauralTopoFilter

//=============================================================================
NTSTATUS
PropertyHandler_BinauralTopology
(
    _In_ PPCPROPERTY_REQUEST      PropertyRequest
)
/*++

Routine Description:

  Redirects property request to miniport object

Arguments:

  PropertyRequest -

Return Value:

  NT status code.

--*/
{
    PAGED_CODE();

    ASSERT(PropertyRequest);

    DPF_ENTER(("[PropertyHandler_BinauralTopology]"));

    // PropertryRequest structure is filled by portcls.
    // MajorTarget is a pointer to miniport object for miniports.
    //
    PCMiniportTopology pMiniport = (PCMiniportTopology)PropertyRequest->MajorTarget;

    return pMiniport->PropertyHandlerGeneric(PropertyRequest);
} // PropertyHandler_BinauralTopology

//=============================================================================
NTSTATUS
CreateBinauralMiniportTopology
(
    _Out_       PUNKNOWN *              Unknown,
    _In_        REFCLSID                RefClsId,
    _In_opt_    PUNKNOWN                UnknownOuter,
    _In_        POOL_FLAGS              PoolFlags,
    _In_        PUNKNOWN                UnknownAdapter,
    _In_opt_    PVOID                   DeviceContext,
    _In_        PENDPOINT_MINIPAIR      MiniportPair
)
{
    return CreateMiniportTopologyVirtualAudioDriver(
        Unknown, RefClsId, UnknownOuter, PoolFlags,
        UnknownAdapter, DeviceContext, MiniportPair);
}

#pragma code_seg()
