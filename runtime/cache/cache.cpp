#include "cache.h"

#include "../runtime.h"
#include "backend.h"

bool RuntimeCacheSave(
    Runtime& runtime,
    const std::wstring& key,
    const std::wstring& valueJson,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->cacheBackend &&
        runtime.host->cacheBackend->save &&
        runtime.host->cacheBackend->save(runtime, key, valueJson, error);
}

bool RuntimeCacheGet(
    Runtime& runtime,
    const std::wstring& key,
    std::wstring& valueJson,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->cacheBackend &&
        runtime.host->cacheBackend->get &&
        runtime.host->cacheBackend->get(runtime, key, valueJson, error);
}

bool RuntimeCacheKeys(
    Runtime& runtime,
    std::wstring& keysJson,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->cacheBackend &&
        runtime.host->cacheBackend->keys &&
        runtime.host->cacheBackend->keys(runtime, keysJson, error);
}

bool RuntimeCacheRemove(
    Runtime& runtime,
    const std::wstring& key,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->cacheBackend &&
        runtime.host->cacheBackend->remove &&
        runtime.host->cacheBackend->remove(runtime, key, error);
}
