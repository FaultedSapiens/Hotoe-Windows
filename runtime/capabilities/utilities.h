#pragma once

#include "../runtime.h"
#include "../request.h"
#include "../response.h"

RuntimeResponse OpenExternalCapability(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse RegisterHotkeyCapability(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse LocalBusAddressCapability(
    Runtime&,
    const RuntimeRequest&
);
