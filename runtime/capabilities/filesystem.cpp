#include "filesystem.h"

#include "../filesystem/filesystem.h"

RuntimeResponse RequestFileContent(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring path;

    if (!request.GetString(L"filePath", path) && !request.GetString(L"path", path))
    {
        return { request.id, request.callId, false, L"", L"Missing path" };
    }

    std::wstring resultJson;

    if (RuntimeReadFile(runtime, path, resultJson))
    {
        return { request.id, request.callId, true, resultJson, L"", true };
    }

    return { request.id, request.callId, false, L"", L"File is missing or unreadable" };
}

RuntimeResponse WriteFileCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring path;
    std::wstring data;
    bool binary = false;

    if (!request.GetString(L"filePath", path) && !request.GetString(L"path", path))
        return { request.id, request.callId, false, L"", L"Missing path" };

    if (!request.GetString(L"content", data) && !request.GetString(L"data", data))
        return { request.id, request.callId, false, L"", L"Missing data" };

    if (!request.GetBool(L"isBase64", binary))
        request.GetBool(L"binary", binary);

    std::wstring error;

    if (RuntimeWriteFile(runtime, path, data, binary, error))
        return { request.id, request.callId, true, L"", L"" };

    return { request.id, request.callId, false, L"", error.empty() ? L"Write failed" : error };
}

RuntimeResponse RemoveFileCapability(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring path;

    if (!request.GetString(L"filePath", path) && !request.GetString(L"path", path))
        return { request.id, request.callId, false, L"", L"Missing path" };

    std::wstring error;

    if (RuntimeRemoveFile(runtime, path, error))
        return { request.id, request.callId, true, L"", L"" };

    return { request.id, request.callId, false, L"", error.empty() ? L"Remove failed" : error };
}

RuntimeResponse ScanDirectory(
    Runtime& runtime,
    const RuntimeRequest& request
)
{
    std::wstring path;

    if (!request.GetString(L"dirPath", path) && !request.GetString(L"path", path))
        return { request.id, request.callId, false, L"", L"Missing path" };

    std::wstring resultJson;

    if (RuntimeScanDirectory(runtime, path, resultJson))
        return { request.id, request.callId, true, resultJson, L"", true };

    return { request.id, request.callId, false, L"", L"Directory is missing or unreadable" };
}
