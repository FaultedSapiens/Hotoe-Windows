#pragma once

#include <string>

struct Runtime;

bool RuntimeExecute(
    Runtime& runtime,
    const std::wstring& command,
    unsigned long timeoutMs,
    bool daemon,
    std::wstring& resultJson,
    std::wstring& error
);

bool RuntimeGetDaemons(
    Runtime& runtime,
    std::wstring& resultJson,
    std::wstring& error
);

bool RuntimeKillDaemon(
    Runtime& runtime,
    unsigned long pid,
    std::wstring& error
);
