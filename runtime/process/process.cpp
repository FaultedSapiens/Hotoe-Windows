#include "process.h"

#include "../runtime.h"
#include "backend.h"

bool RuntimeExecute(
    Runtime& runtime,
    const std::wstring& command,
    unsigned long timeoutMs,
    bool daemon,
    std::wstring& resultJson,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->processBackend &&
        runtime.host->processBackend->execute &&
        runtime.host->processBackend->execute(runtime, command, timeoutMs, daemon, resultJson, error);
}

bool RuntimeGetDaemons(
    Runtime& runtime,
    std::wstring& resultJson,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->processBackend &&
        runtime.host->processBackend->getDaemons &&
        runtime.host->processBackend->getDaemons(runtime, resultJson, error);
}

bool RuntimeKillDaemon(
    Runtime& runtime,
    unsigned long pid,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->processBackend &&
        runtime.host->processBackend->killDaemon &&
        runtime.host->processBackend->killDaemon(runtime, pid, error);
}
