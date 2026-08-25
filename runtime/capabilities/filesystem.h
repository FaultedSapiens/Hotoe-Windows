#pragma once

#include "../runtime.h"
#include "../request.h"
#include "../response.h"

RuntimeResponse RequestFileContent(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse WriteFileCapability(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse RemoveFileCapability(
    Runtime&,
    const RuntimeRequest&
);

RuntimeResponse ScanDirectory(
    Runtime&,
    const RuntimeRequest&
);
