#include "utilities.h"

#include "../utilities/utilities.h"

RuntimeResponse OpenExternalCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring target;

    if (!request.GetString(L"target", target) &&
        !request.GetString(L"uri", target) &&
        !request.GetString(L"url", target) &&
        !request.GetString(L"BROWSE", target))
    {
        return { request.id, request.callId, false, L"", L"Missing external target" };
    }

    std::wstring error;

    if (RuntimeOpenExternal(runtime, target, error))
        return { request.id, request.callId, true, L"", L"" };

    return { request.id, request.callId, false, L"", error.empty() ? L"Open external failed" : error };
}

RuntimeResponse RegisterHotkeyCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring shortcut;
    std::wstring eventName;

    if (!request.GetString(L"accelerator", shortcut) && !request.GetString(L"shortcut", shortcut))
        return { request.id, request.callId, false, L"", L"Missing hotkey shortcut" };

    if (!request.GetString(L"eventName", eventName) && !request.GetString(L"event", eventName))
        return { request.id, request.callId, false, L"", L"Missing hotkey event" };

    std::wstring error;

    if (RuntimeRegisterHotkey(runtime, shortcut, eventName, error))
        return { request.id, request.callId, true, L"", L"" };

    return { request.id, request.callId, false, L"", error.empty() ? L"Hotkey registration failed" : error };
}
