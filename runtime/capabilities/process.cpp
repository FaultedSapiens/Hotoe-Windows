#include "process.h"

#include "../process/process.h"

RuntimeResponse ExecuteCommand(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring command;

    if (!request.GetString(L"cmd", command) && !request.GetString(L"command", command))
        return { request.id, request.callId, false, L"", L"Missing command" };

    bool daemon = false;
    double timeout = 30000.0;

    request.GetBool(L"daemon", daemon);
    request.GetNumber(L"timeout", timeout);

    if (timeout < 1.0)
        return { request.id, request.callId, false, L"", L"Invalid timeout" };

    std::wstring resultJson;
    std::wstring error;

    if (RuntimeExecute(runtime, command, static_cast<unsigned long>(timeout), daemon, resultJson, error))
        return { request.id, request.callId, true, resultJson, L"", true };

    return { request.id, request.callId, false, L"", error.empty() ? L"Command execution failed" : error };
}

RuntimeResponse GetDaemonsCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring resultJson;
    std::wstring error;

    if (RuntimeGetDaemons(runtime, resultJson, error))
        return { request.id, request.callId, true, resultJson, L"", true };

    return { request.id, request.callId, false, L"", error.empty() ? L"Daemon listing failed" : error };
}

RuntimeResponse KillDaemonCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    double pidNumber = 0.0;

    if ((!request.GetNumber(L"id", pidNumber) && !request.GetNumber(L"pid", pidNumber)) || pidNumber <= 0)
        return { request.id, request.callId, false, L"", L"Invalid daemon pid" };

    std::wstring error;

    if (RuntimeKillDaemon(runtime, static_cast<unsigned long>(pidNumber), error))
        return { request.id, request.callId, true, L"", L"" };

    return { request.id, request.callId, false, L"", error.empty() ? L"Daemon kill failed" : error };
}
