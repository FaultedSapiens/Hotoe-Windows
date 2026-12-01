#pragma once

#include <string>

struct Runtime;

struct RuntimeProcessBackend
{
    bool (*execute)(Runtime&, const std::wstring&, unsigned long, bool, std::wstring&, std::wstring&) = nullptr;
    bool (*getDaemons)(Runtime&, std::wstring&, std::wstring&) = nullptr;
    bool (*killDaemon)(Runtime&, unsigned long, std::wstring&) = nullptr;
};
