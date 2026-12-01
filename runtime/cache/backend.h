#pragma once

#include <string>

struct Runtime;

struct RuntimeCacheBackend
{
    bool (*save)(Runtime&, const std::wstring&, const std::wstring&, std::wstring&) = nullptr;
    bool (*get)(Runtime&, const std::wstring&, std::wstring&, std::wstring&) = nullptr;
    bool (*keys)(Runtime&, std::wstring&, std::wstring&) = nullptr;
    bool (*remove)(Runtime&, const std::wstring&, std::wstring&) = nullptr;
};
