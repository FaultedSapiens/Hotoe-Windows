#include "cache.h"

#include "../cache/cache.h"

RuntimeResponse SaveToCache(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring key;
    std::wstring valueJson;

    if (!request.GetString(L"key", key))
        return { request.id, request.callId, false, L"", L"Missing cache key" };

    if (!request.GetJsonValue(L"data", valueJson) && !request.GetJsonValue(L"value", valueJson))
        return { request.id, request.callId, false, L"", L"Missing cache value" };

    std::wstring error;

    if (RuntimeCacheSave(runtime, key, valueJson, error))
        return { request.id, request.callId, true, L"", L"" };

    return { request.id, request.callId, false, L"", error.empty() ? L"Cache save failed" : error };
}

RuntimeResponse GetValueFromCache(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring key;

    if (!request.GetString(L"key", key))
        return { request.id, request.callId, false, L"", L"Missing cache key" };

    std::wstring valueJson;
    std::wstring error;

    if (RuntimeCacheGet(runtime, key, valueJson, error))
        return { request.id, request.callId, true, valueJson, L"", true };

    return { request.id, request.callId, false, L"", error.empty() ? L"Cache value not found" : error };
}

RuntimeResponse GetKeyValues(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring keysJson;
    std::wstring error;

    if (RuntimeCacheKeys(runtime, keysJson, error))
        return { request.id, request.callId, true, keysJson, L"", true };

    return { request.id, request.callId, false, L"", error.empty() ? L"Cache key enumeration failed" : error };
}

RuntimeResponse DeleteFromCache(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring key;

    if (!request.GetString(L"key", key))
        return { request.id, request.callId, false, L"", L"Missing cache key" };

    std::wstring error;

    if (RuntimeCacheRemove(runtime, key, error))
        return { request.id, request.callId, true, L"", L"" };

    return { request.id, request.callId, false, L"", error.empty() ? L"Cache delete failed" : error };
}
