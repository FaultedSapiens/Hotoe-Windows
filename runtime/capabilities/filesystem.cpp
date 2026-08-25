#include "filesystem.h"

#include "../filesystem/filesystem.h"

RuntimeResponse RequestFileContent(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring path;

    if (!request.GetString(L"path", path))
    {
        return { request.id, false, L"", L"Missing path" };
    }

    std::wstring resultJson;

    if (RuntimeReadFile(runtime, path, resultJson))
    {
        return { request.id, true, resultJson, L"", true };
    }

    return { request.id, false, L"", L"File is missing or unreadable" };
}

RuntimeResponse WriteFileCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring path;
    std::wstring data;
    bool binary = false;

    if (!request.GetString(L"path", path))
        return { request.id, false, L"", L"Missing path" };

    if (!request.GetString(L"data", data))
        return { request.id, false, L"", L"Missing data" };

    request.GetBool(L"binary", binary);

    std::wstring error;

    if (RuntimeWriteFile(runtime, path, data, binary, error))
        return { request.id, true, L"", L"" };

    return { request.id, false, L"", error.empty() ? L"Write failed" : error };
}

RuntimeResponse RemoveFileCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring path;

    if (!request.GetString(L"path", path))
        return { request.id, false, L"", L"Missing path" };

    std::wstring error;

    if (RuntimeRemoveFile(runtime, path, error))
        return { request.id, true, L"", L"" };

    return { request.id, false, L"", error.empty() ? L"Remove failed" : error };
}

RuntimeResponse ScanDirectory(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring path;

    if (!request.GetString(L"path", path))
        return { request.id, false, L"", L"Missing path" };

    std::wstring resultJson;

    if (RuntimeScanDirectory(runtime, path, resultJson))
        return { request.id, true, resultJson, L"", true };

    return { request.id, false, L"", L"Directory is missing or unreadable" };
}
