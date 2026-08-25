#pragma once

#include <string>

struct Runtime;

struct RuntimeUtilityBackend
{
    bool (*openExternal)(Runtime&, const std::wstring&, std::wstring&) = nullptr;
    bool (*registerHotkey)(Runtime&, const std::wstring&, const std::wstring&, std::wstring&) = nullptr;
    bool (*localBusAddress)(Runtime&, std::wstring&) = nullptr;
};
