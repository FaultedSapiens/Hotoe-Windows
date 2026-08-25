#include "utilities.h"

#include "../utilities/utilities.h"

RuntimeResponse OpenExternalCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring target;

    if (!request.GetString(L"target", target))
        return { request.id, false, L"", L"Missing external target" };

    std::wstring error;

    if (RuntimeOpenExternal(runtime, target, error))
        return { request.id, true, L"", L"" };

    return { request.id, false, L"", error.empty() ? L"Open external failed" : error };
}

RuntimeResponse RegisterHotkeyCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring shortcut;
    std::wstring eventName;

    if (!request.GetString(L"shortcut", shortcut))
        return { request.id, false, L"", L"Missing hotkey shortcut" };

    if (!request.GetString(L"event", eventName))
        return { request.id, false, L"", L"Missing hotkey event" };

    std::wstring error;

    if (RuntimeRegisterHotkey(runtime, shortcut, eventName, error))
        return { request.id, true, L"", L"" };

    return { request.id, false, L"", error.empty() ? L"Hotkey registration failed" : error };
}

RuntimeResponse LocalBusAddressCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring address;

    if (RuntimeLocalBusAddress(runtime, address))
        return { request.id, true, address, L"" };

    return { request.id, false, L"", L"Local bus address is unavailable" };
}
