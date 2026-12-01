#pragma once

struct Manifest;
struct Runtime;
struct RuntimeIpcBackend;
struct RuntimeFilesystemBackend;
struct RuntimeCacheBackend;
struct RuntimeProcessBackend;
struct RuntimeUtilityBackend;

struct RuntimeHost
{
    bool (*closeApplication)(Runtime&) = nullptr;
    bool (*recalculateInputRegions)(Runtime&) = nullptr;
    bool (*dispatchFocusEvent)(Runtime&, bool) = nullptr;
    bool (*dispatchBusMessage)(Runtime&, const wchar_t*) = nullptr;

    RuntimeIpcBackend* ipcBackend = nullptr;
    RuntimeFilesystemBackend* filesystemBackend = nullptr;
    RuntimeCacheBackend* cacheBackend = nullptr;
    RuntimeProcessBackend* processBackend = nullptr;
    RuntimeUtilityBackend* utilityBackend = nullptr;
};

struct Runtime
{
    Manifest* manifest = nullptr;
    RuntimeHost* host = nullptr;
};
