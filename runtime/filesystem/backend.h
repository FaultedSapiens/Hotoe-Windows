#pragma once

#include <string>

struct Runtime;

struct RuntimeFilesystemBackend
{
    bool (*readFile)(Runtime&, const std::wstring&, std::wstring&) = nullptr;
    bool (*writeFile)(Runtime&, const std::wstring&, const std::wstring&, bool, std::wstring&) = nullptr;
    bool (*removeFile)(Runtime&, const std::wstring&, std::wstring&) = nullptr;
    bool (*scanDirectory)(Runtime&, const std::wstring&, std::wstring&) = nullptr;
};
