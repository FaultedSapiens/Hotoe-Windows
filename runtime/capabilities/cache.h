#pragma once

#include "../runtime.h"
#include "../request.h"
#include "../response.h"

RuntimeResponse SaveToCache(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse GetValueFromCache(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse GetKeyValues(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse DeleteFromCache(
    Runtime&,
    const RuntimeRequest&
);
