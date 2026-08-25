#pragma once

#include <string>

struct RuntimeRequest
{
    int id = 0;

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
