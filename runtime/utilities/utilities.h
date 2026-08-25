#pragma once

#include <string>

struct Runtime;

bool RuntimeOpenExternal(
    Runtime& runtime,
    const std::wstring& target,
    std::wstring& error
);

bool RuntimeRegisterHotkey(
    Runtime& runtime,
    const std::wstring& shortcut,
    const std::wstring& eventName,
    std::wstring& error
);

bool RuntimeLocalBusAddress(
    Runtime& runtime,
    std::wstring& address
);
