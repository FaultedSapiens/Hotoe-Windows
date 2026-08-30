#pragma once

#include <string>
#include <cstddef>

size_t FindJsonValueStart(
    const std::wstring& json,
    const std::wstring& key
);

bool ExtractJsonValue(
    const std::wstring& json,
    size_t startPos,
    std::wstring& value
);

struct RuntimeRequest
{
    int id = 0;

    std::wstring callId;

    std::wstring capability;

    std::wstring json;

    bool GetString(
        const std::wstring& key,
        std::wstring& value
    ) const;

    bool GetBool(
        const std::wstring& key,
        bool& value
    ) const;

    bool GetNumber(
        const std::wstring& key,
        double& value
    ) const;

    bool GetJsonValue(
        const std::wstring& key,
        std::wstring& value
    ) const;
};
