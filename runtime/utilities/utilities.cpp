#include "utilities.h"

#include "../runtime.h"
#include "backend.h"

bool RuntimeOpenExternal(
    Runtime& runtime,
    const std::wstring& target,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->utilityBackend &&
        runtime.host->utilityBackend->openExternal &&
        runtime.host->utilityBackend->openExternal(runtime, target, error);
}

bool RuntimeRegisterHotkey(
    Runtime& runtime,
    const std::wstring& shortcut,
    const std::wstring& eventName,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->utilityBackend &&
        runtime.host->utilityBackend->registerHotkey &&
        runtime.host->utilityBackend->registerHotkey(runtime, shortcut, eventName, error);
}

bool RuntimeLocalBusAddress(
    Runtime& runtime,
    std::wstring& address
)
{
    return
        runtime.host &&
        runtime.host->utilityBackend &&
        runtime.host->utilityBackend->localBusAddress &&
        runtime.host->utilityBackend->localBusAddress(runtime, address);
}
