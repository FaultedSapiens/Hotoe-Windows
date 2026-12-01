#include "filesystem.h"

#include "../runtime.h"
#include "backend.h"

bool RuntimeReadFile(
    Runtime& runtime,
    const std::wstring& path,
    std::wstring& resultJson
)
{
    return
        runtime.host &&
        runtime.host->filesystemBackend &&
        runtime.host->filesystemBackend->readFile &&
        runtime.host->filesystemBackend->readFile(runtime, path, resultJson);
}

bool RuntimeWriteFile(
    Runtime& runtime,
    const std::wstring& path,
    const std::wstring& data,
    bool binary,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->filesystemBackend &&
        runtime.host->filesystemBackend->writeFile &&
        runtime.host->filesystemBackend->writeFile(runtime, path, data, binary, error);
}

bool RuntimeRemoveFile(
    Runtime& runtime,
    const std::wstring& path,
    std::wstring& error
)
{
    return
        runtime.host &&
        runtime.host->filesystemBackend &&
        runtime.host->filesystemBackend->removeFile &&
        runtime.host->filesystemBackend->removeFile(runtime, path, error);
}

bool RuntimeScanDirectory(
    Runtime& runtime,
    const std::wstring& path,
    std::wstring& resultJson
)
{
    return
        runtime.host &&
        runtime.host->filesystemBackend &&
        runtime.host->filesystemBackend->scanDirectory &&
        runtime.host->filesystemBackend->scanDirectory(runtime, path, resultJson);
}
