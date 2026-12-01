#pragma once

#include <string>

struct Runtime;

bool RuntimeCacheSave(
    Runtime& runtime,
    const std::wstring& key,
    const std::wstring& valueJson,
    std::wstring& error
);

bool RuntimeCacheGet(
    Runtime& runtime,
    const std::wstring& key,
    std::wstring& valueJson,
    std::wstring& error
);

bool RuntimeCacheKeys(
    Runtime& runtime,
    std::wstring& keysJson,
    std::wstring& error
);

bool RuntimeCacheRemove(
    Runtime& runtime,
    const std::wstring& key,
    std::wstring& error
);
