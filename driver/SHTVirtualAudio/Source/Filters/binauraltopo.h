/*++

Copyright (c) Microsoft Corporation All Rights Reserved

Module Name:

    binauraltopo.h

Abstract:

    Declaration of topology miniport for the SHT Binaural Out endpoint.
--*/

#ifndef _SHTVA_BINAURALTOPO_H_
#define _SHTVA_BINAURALTOPO_H_

#include "definitions.h"

class CMiniportTopology;

NTSTATUS
CreateBinauralMiniportTopology(
    _Out_       PUNKNOWN *,
    _In_        REFCLSID,
    _In_opt_    PUNKNOWN,
    _In_        POOL_FLAGS,
    _In_        PUNKNOWN,
    _In_opt_    PVOID,
    _In_        PENDPOINT_MINIPAIR
);

NTSTATUS PropertyHandler_BinauralTopoFilter(_In_ PPCPROPERTY_REQUEST PropertyRequest);

NTSTATUS PropertyHandler_BinauralTopology(_In_ PPCPROPERTY_REQUEST PropertyRequest);

#endif // _SHTVA_BINAURALTOPO_H_
