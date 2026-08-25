#pragma once

#include "../runtime.h"
#include "../request.h"
#include "../response.h"

RuntimeResponse ExecuteCommand(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse GetDaemonsCapability(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse KillDaemonCapability(
    Runtime&,
    const RuntimeRequest&
);
