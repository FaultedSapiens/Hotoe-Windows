#pragma once

#include <string>

struct Runtime;

bool RuntimeReadFile(
    Runtime& runtime,
    const std::wstring& path,
    std::wstring& resultJson
);

bool RuntimeWriteFile(
    Runtime& runtime,
    const std::wstring& path,
    const std::wstring& data,
    bool binary,
    std::wstring& error
);

bool RuntimeRemoveFile(
    Runtime& runtime,
    const std::wstring& path,
    std::wstring& error
);

bool RuntimeScanDirectory(
    Runtime& runtime,
    const std::wstring& path,
    std::wstring& resultJson
);
