#include "sirs.h"

RuntimeResponse RecalculateInputRegions(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    if (
        runtime.host &&
        runtime.host->recalculateInputRegions &&
        runtime.host->recalculateInputRegions(runtime)
    )
    {
        return
        {
            request.id,
            request.callId,
            true,
            L"requested",
            L""
        };
    }

    return
    {
        request.id,
        request.callId,
        false,
        L"",
        L"Input-region recalculation is unavailable"
    };
}
