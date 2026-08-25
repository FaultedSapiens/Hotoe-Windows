#pragma once

#include <string>

struct RuntimeResponse
{
    int id = 0;

    bool ok = false;

    std::wstring result;

    std::wstring error;

    bool resultIsJson = false;
};

std::wstring SerializeResponse(
    const RuntimeResponse& response
);
