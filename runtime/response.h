#pragma once

#include <string>

struct RuntimeResponse
{
    int id = 0;

    std::wstring callId;

    bool ok = false;

    std::wstring result;

    std::wstring error;

    bool resultIsJson = false;
};

std::wstring EscapeJsonString(
    const std::wstring& value
);

std::wstring SerializeResponse(
    const RuntimeResponse& response
);
