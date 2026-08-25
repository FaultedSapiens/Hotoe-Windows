#pragma once

#include "filesystem/backend.h"
#include "cache/backend.h"
#include "process/backend.h"
#include "utilities/backend.h"

void InitializeWindowsRuntimeBackends(
    RuntimeFilesystemBackend& filesystem,
    RuntimeCacheBackend& cache,
    RuntimeProcessBackend& process,
    RuntimeUtilityBackend& utilities
);

bool WindowsRuntimeHandleHotkey(
    Runtime& runtime,
    unsigned long hotkeyId
);

void ShutdownWindowsRuntimeBackends();
