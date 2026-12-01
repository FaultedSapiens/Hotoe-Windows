#include "windows_backend.h"

#include "response.h"
#include "runtime.h"

#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <wincrypt.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace
{
struct ManagedDaemon
{
    DWORD pid = 0;
    HANDLE process = nullptr;
    HANDLE job = nullptr;
    std::wstring command;
};

std::mutex gBackendMutex;
std::vector<ManagedDaemon> gDaemons;
std::unordered_map<int, std::wstring> gHotkeys;
int gNextHotkeyId = 1000;

HANDLE CreateProcessJob(HANDLE hProcess)
{
    HANDLE hJob = CreateJobObjectW(nullptr, nullptr);
    if (!hJob)
        return nullptr;

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli{};
    jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(hJob, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli)) ||
        !AssignProcessToJobObject(hJob, hProcess))
    {
        CloseHandle(hJob);
        return nullptr;
    }

    return hJob;
}

std::wstring Utf8ToWide(
    const std::string& value,
    bool strict = true
)
{
    if (value.empty())
        return L"";

    const DWORD flags =
        strict ? MB_ERR_INVALID_CHARS : 0;

    int size =
        MultiByteToWideChar(
            CP_UTF8,
            flags,
            value.data(),
            static_cast<int>(value.size()),
            nullptr,
            0
        );

    if (size <= 0)
        return L"";

    std::wstring result(size, L'\0');

    if (
        MultiByteToWideChar(
            CP_UTF8,
            flags,
            value.data(),
            static_cast<int>(value.size()),
            result.data(),
            size
        ) <= 0
    )
    {
        return L"";
    }

    return result;
}

std::string WideToUtf8(
    const std::wstring& value
)
{
    if (value.empty())
        return "";

    int size =
        WideCharToMultiByte(
            CP_UTF8,
            0,
            value.data(),
            static_cast<int>(value.size()),
            nullptr,
            0,
            nullptr,
            nullptr
        );

    if (size <= 0)
        return "";

    std::string result(size, '\0');

    WideCharToMultiByte(
        CP_UTF8,
        0,
        value.data(),
        static_cast<int>(value.size()),
        result.data(),
        size,
        nullptr,
        nullptr
    );

    return result;
}

std::wstring KnownFolder(
    const KNOWNFOLDERID& id
)
{
    PWSTR path = nullptr;

    HRESULT hr =
        SHGetKnownFolderPath(
            id,
            KF_FLAG_DEFAULT,
            nullptr,
            &path
        );

    if (FAILED(hr) || !path)
        return L"";

    std::wstring result(path);
    CoTaskMemFree(path);
    return result;
}

std::wstring ResolvePathAlias(
    const std::wstring& path
)
{
    if (path.empty())
        return L"";

    auto suffix = [](const std::wstring& value, size_t n) {
        if (value.length() == n)
            return std::wstring();

        if (
            value.length() > n &&
            (value[n] == L'\\' || value[n] == L'/')
        )
        {
            return value.substr(n + 1);
        }

        return std::wstring();
    };

    std::wstring base;
    std::wstring rest;

    if (path == L"~" || path.rfind(L"~/", 0) == 0 || path.rfind(L"~\\", 0) == 0)
    {
        base = KnownFolder(FOLDERID_Profile);
        rest = suffix(path, 1);
    }
    else
    {
        static const std::pair<const wchar_t*, const KNOWNFOLDERID*> aliases[] =
        {
            { L"$HOME", &FOLDERID_Profile },
            { L"$CONFIG", &FOLDERID_RoamingAppData },
            { L"$DATA", &FOLDERID_LocalAppData },
            { L"$CACHE", &FOLDERID_LocalAppData },
            { L"$DOWNLOADS", &FOLDERID_Downloads },
            { L"$DOCUMENTS", &FOLDERID_Documents },
            { L"$DESKTOP", &FOLDERID_Desktop },
            { L"$VIDEOS", &FOLDERID_Videos },
            { L"$PICTURES", &FOLDERID_Pictures },
            { L"$MUSIC", &FOLDERID_Music }
        };

        for (const auto& alias : aliases)
        {
            const std::wstring name(alias.first);

            if (
                path == name ||
                path.rfind(name + L"/", 0) == 0 ||
                path.rfind(name + L"\\", 0) == 0
            )
            {
                base = KnownFolder(*alias.second);
                rest = suffix(path, name.length());
                // Map certain aliases into Hotoe-scoped subfolders rather
                // than exposing the user's entire AppData roots.
                if (name == L"$CONFIG")
                    base += L"\\Hotoe\\config"; // %APPDATA%\Hotoe\config

                if (name == L"$DATA")
                    base += L"\\Hotoe\\data";   // %LOCALAPPDATA%\Hotoe\data

                if (name == L"$CACHE")
                    base += L"\\Hotoe\\cache";  // %LOCALAPPDATA%\Hotoe\cache

                break;
            }
        }
    }

    if (base.empty())
        return path;

    if (rest.empty())
        return base;

    return (std::filesystem::path(base) / std::filesystem::path(rest)).wstring();
}

std::vector<unsigned char> ReadBytes(
    const std::wstring& path
)
{
    std::ifstream file(
        std::filesystem::path(path),
        std::ios::binary
    );

    if (!file)
        return {};

    return std::vector<unsigned char>(
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    );
}

std::wstring MimeForPath(
    const std::wstring& path
)
{
    std::wstring ext =
        std::filesystem::path(path).extension().wstring();

    std::transform(ext.begin(), ext.end(), ext.begin(), towlower);

    if (ext == L".html" || ext == L".htm") return L"text/html";
    if (ext == L".css") return L"text/css";
    if (ext == L".js" || ext == L".mjs") return L"text/javascript";
    if (ext == L".json") return L"application/json";
    if (ext == L".txt" || ext == L".md" || ext == L".csv" || ext == L".log") return L"text/plain";
    if (ext == L".svg") return L"image/svg+xml";
    if (ext == L".png") return L"image/png";
    if (ext == L".jpg" || ext == L".jpeg") return L"image/jpeg";
    if (ext == L".gif") return L"image/gif";
    if (ext == L".webp") return L"image/webp";
    if (ext == L".pdf") return L"application/pdf";
    if (ext == L".wasm") return L"application/wasm";

    return L"application/octet-stream";
}

bool IsTextMime(
    const std::wstring& mime
)
{
    return
        mime.rfind(L"text/", 0) == 0 ||
        mime == L"application/json" ||
        mime == L"image/svg+xml";
}

std::wstring Base64Encode(
    const std::vector<unsigned char>& bytes
)
{
    if (bytes.empty())
        return L"";

    DWORD size = 0;

    if (
        !CryptBinaryToStringW(
            bytes.data(),
            static_cast<DWORD>(bytes.size()),
            CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF,
            nullptr,
            &size
        )
    )
    {
        return L"";
    }

    std::wstring encoded(size, L'\0');

    if (
        !CryptBinaryToStringW(
            bytes.data(),
            static_cast<DWORD>(bytes.size()),
            CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF,
            encoded.data(),
            &size
        )
    )
    {
        return L"";
    }

    if (!encoded.empty() && encoded.back() == L'\0')
        encoded.pop_back();

    return encoded;
}

bool Base64Decode(
    const std::wstring& encoded,
    std::vector<unsigned char>& bytes
)
{
    DWORD size = 0;

    if (
        !CryptStringToBinaryW(
            encoded.c_str(),
            static_cast<DWORD>(encoded.length()),
            CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT,
            nullptr,
            &size,
            nullptr,
            nullptr
        )
    )
    {
        return false;
    }

    bytes.assign(size, 0);

    return
        CryptStringToBinaryW(
            encoded.c_str(),
            static_cast<DWORD>(encoded.length()),
            CRYPT_STRING_BASE64 | CRYPT_STRING_STRICT,
            bytes.data(),
            &size,
            nullptr,
            nullptr
        ) != FALSE;
}

bool LooksLikeJsonValue(
    const std::wstring& json
)
{
    std::wstring trimmed = json;

    while (!trimmed.empty() && iswspace(trimmed.front()))
        trimmed.erase(trimmed.begin());

    while (!trimmed.empty() && iswspace(trimmed.back()))
        trimmed.pop_back();

    if (trimmed.empty())
        return false;

    wchar_t first = trimmed.front();
    wchar_t last = trimmed.back();

    return
        (first == L'{' && last == L'}') ||
        (first == L'[' && last == L']') ||
        (first == L'"' && last == L'"') ||
        trimmed == L"true" ||
        trimmed == L"false" ||
        trimmed == L"null" ||
        first == L'-' ||
        iswdigit(first);
}

std::wstring HexKey(
    const std::wstring& key
)
{
    const std::string utf8 = WideToUtf8(key);
    static const wchar_t digits[] = L"0123456789abcdef";
    std::wstring hex;

    for (unsigned char byte : utf8)
    {
        hex.push_back(digits[byte >> 4]);
        hex.push_back(digits[byte & 0xf]);
    }

    return hex.empty() ? L"empty" : hex;
}

std::wstring CacheRoot()
{
    std::wstring root = KnownFolder(FOLDERID_LocalAppData);

    if (root.empty())
        root = L".";

    return (std::filesystem::path(root) / L"Hotoe" / L"Cache" / L"default").wstring();
}

void EnsureApplicationFolders()
{
    const std::wstring config = ResolvePathAlias(L"$CONFIG");
    const std::wstring data = ResolvePathAlias(L"$DATA");
    const std::wstring cache = ResolvePathAlias(L"$CACHE");
    std::error_code ec;
    if (!config.empty()) std::filesystem::create_directories(config, ec);
    ec.clear();
    if (!data.empty()) std::filesystem::create_directories(data, ec);
    ec.clear();
    if (!cache.empty()) std::filesystem::create_directories(cache, ec);
}

bool ReadCacheFile(
    const std::filesystem::path& path,
    std::wstring& key,
    std::wstring& value
)
{
    std::ifstream file(path, std::ios::binary);

    if (!file)
        return false;

    std::string contents{
        std::istreambuf_iterator<char>(file),
        std::istreambuf_iterator<char>()
    };

    const size_t split = contents.find('\n');

    if (split == std::string::npos)
        return false;

    key = Utf8ToWide(contents.substr(0, split), true);
    value = Utf8ToWide(contents.substr(split + 1), true);

    return !key.empty() && LooksLikeJsonValue(value);
}

std::wstring QuoteJson(
    const std::wstring& value
)
{
    return L"\"" + EscapeJsonString(value) + L"\"";
}

bool WindowsReadFile(
    Runtime&,
    const std::wstring& requestedPath,
    std::wstring& resultJson
)
{
    const std::wstring path = ResolvePathAlias(requestedPath);
    DWORD attributes = GetFileAttributesW(path.c_str());

    if (
        attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY)
    )
    {
        return false;
    }

    std::vector<unsigned char> bytes = ReadBytes(path);
    const std::wstring mime = MimeForPath(path);

    if (IsTextMime(mime))
    {
        std::string raw(bytes.begin(), bytes.end());
        std::wstring content = Utf8ToWide(raw, true);

        if (!raw.empty() && content.empty())
            return false;

        resultJson =
            L"{\"type\":\"text\",\"mime\":" +
            QuoteJson(mime) +
            L",\"content\":" +
            QuoteJson(content) +
            L"}";

        return true;
    }

    std::wstring encoded = Base64Encode(bytes);

    resultJson =
    L"{"
    L"\"type\":\"binary\","
    L"\"mime\":" +
    QuoteJson(mime) +
    L",\"encoded\":" +
    QuoteJson(std::wstring(encoded.begin(), encoded.end())) +
    L",\"content\":" +
    QuoteJson(
        L"data:" +
        mime +
        L";base64," +
        std::wstring(encoded.begin(), encoded.end())
    ) +
    L"}";

    return true;
}

bool WindowsWriteFile(
    Runtime&,
    const std::wstring& requestedPath,
    const std::wstring& data,
    bool binary,
    std::wstring& error
)
{
    const std::filesystem::path path(ResolvePathAlias(requestedPath));

    try
    {
        if (path.has_parent_path())
            std::filesystem::create_directories(path.parent_path());

        std::vector<unsigned char> bytes;

        if (binary)
        {
            std::wstring encoded = data;
            const std::wstring marker = L";base64,";
            size_t markerAt = encoded.find(marker);

            if (markerAt != std::wstring::npos)
                encoded = encoded.substr(markerAt + marker.length());

            if (!Base64Decode(encoded, bytes))
            {
                error = L"Invalid Base64 data";
                return false;
            }
        }
        else
        {
            std::string utf8 = WideToUtf8(data);
            bytes.assign(utf8.begin(), utf8.end());
        }

        std::ofstream file(path, std::ios::binary | std::ios::trunc);

        if (!file)
        {
            error = L"File could not be opened for writing";
            return false;
        }

        if (!bytes.empty())
            file.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());

        return file.good();
    }
    catch (const std::exception& ex)
    {
        error = Utf8ToWide(ex.what(), false);
        return false;
    }
}

bool WindowsRemoveFile(
    Runtime&,
    const std::wstring& requestedPath,
    std::wstring& error
)
{
    const std::wstring path = ResolvePathAlias(requestedPath);
    DWORD attributes = GetFileAttributesW(path.c_str());

    if (attributes == INVALID_FILE_ATTRIBUTES)
    {
        error = L"File does not exist";
        return false;
    }

    if (attributes & FILE_ATTRIBUTE_DIRECTORY)
    {
        error = L"Refusing to remove a directory";
        return false;
    }

    if (!DeleteFileW(path.c_str()))
    {
        error = L"DeleteFile failed with error " + std::to_wstring(GetLastError());
        return false;
    }

    return true;
}

bool WindowsScanDirectory(
    Runtime&,
    const std::wstring& requestedPath,
    std::wstring& resultJson
)
{
    const std::filesystem::path root(ResolvePathAlias(requestedPath));

    try
    {
        if (!std::filesystem::is_directory(root))
            return false;

        resultJson = L"{\"items\":[";
        bool first = true;

        for (const auto& entry : std::filesystem::directory_iterator(root))
        {
            if (!first)
                resultJson += L",";

            first = false;

            const bool isDir = entry.is_directory();
            uintmax_t size = 0;

            if (!isDir)
            {
                std::error_code ec;
                size = entry.file_size(ec);
                if (ec)
                    size = 0;
            }

            resultJson +=
                L"[" +
                QuoteJson(entry.path().filename().wstring()) +
                L"," +
                QuoteJson(entry.path().wstring()) +
                L"," +
                (isDir ? L"true" : L"false") +
                L"," +
                std::to_wstring(size) +
                L"]";
        }

        resultJson += L"]}";
        return true;
    }
    catch (...)
    {
        return false;
    }
}

bool WindowsCacheSave(
    Runtime&,
    const std::wstring& key,
    const std::wstring& valueJson,
    std::wstring& error
)
{
    if (key.empty() || !LooksLikeJsonValue(valueJson))
    {
        error = L"Invalid cache key or JSON value";
        return false;
    }

    try
    {
        std::filesystem::path root(CacheRoot());
        std::filesystem::create_directories(root);
        std::ofstream file(root / (HexKey(key) + L".json"), std::ios::binary | std::ios::trunc);

        if (!file)
        {
            error = L"Cache file could not be opened";
            return false;
        }

        file << WideToUtf8(key) << "\n" << WideToUtf8(valueJson);
        return file.good();
    }
    catch (const std::exception& ex)
    {
        error = Utf8ToWide(ex.what(), false);
        return false;
    }
}

bool WindowsCacheGet(
    Runtime&,
    const std::wstring& key,
    std::wstring& valueJson,
    std::wstring& error
)
{
    std::wstring storedKey;
    std::filesystem::path path =
        std::filesystem::path(CacheRoot()) / (HexKey(key) + L".json");

    if (!std::filesystem::exists(path))
    {
        error = L"Cache value not found";
        return false;
    }

    if (!ReadCacheFile(path, storedKey, valueJson) || storedKey != key)
    {
        error = L"Cache value is corrupt";
        return false;
    }

    return true;
}

bool WindowsCacheKeys(
    Runtime&,
    std::wstring& keysJson,
    std::wstring& error
)
{
    try
    {
        std::filesystem::path root(CacheRoot());
        std::filesystem::create_directories(root);
        keysJson = L"{";
        bool first = true;

        for (const auto& entry : std::filesystem::directory_iterator(root))
        {
            if (entry.path().extension() != L".json")
                continue;

            std::wstring key;
            std::wstring value;

            if (!ReadCacheFile(entry.path(), key, value))
                continue;

            if (!first)
                keysJson += L",";

            first = false;
            keysJson += QuoteJson(key) + L":" + value;
        }

        keysJson += L"}";
        return true;
    }
    catch (const std::exception& ex)
    {
        error = Utf8ToWide(ex.what(), false);
        return false;
    }
}

bool WindowsCacheRemove(
    Runtime&,
    const std::wstring& key,
    std::wstring& error
)
{
    try
    {
        std::filesystem::path path =
            std::filesystem::path(CacheRoot()) / (HexKey(key) + L".json");

        if (!std::filesystem::exists(path))
        {
            error = L"Cache value not found";
            return false;
        }

        return std::filesystem::remove(path);
    }
    catch (const std::exception& ex)
    {
        error = Utf8ToWide(ex.what(), false);
        return false;
    }
}

void ReadPipeToString(
    HANDLE pipe,
    std::string& output
)
{
    char buffer[4096];
    DWORD read = 0;

    while (ReadFile(pipe, buffer, sizeof(buffer), &read, nullptr) && read > 0)
        output.append(buffer, buffer + read);
}

bool CreateChildProcess(
    const std::wstring& command,
    bool capture,
    PROCESS_INFORMATION& processInformation,
    HANDLE& stdoutRead,
    HANDLE& stderrRead,
    std::wstring& error
)
{
    SECURITY_ATTRIBUTES security{};
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    HANDLE stdoutWrite = nullptr;
    HANDLE stderrWrite = nullptr;

    if (capture)
    {
        if (!CreatePipe(&stdoutRead, &stdoutWrite, &security, 0))
        {
            error = L"Pipe creation failed";
            return false;
        }

        if (!CreatePipe(&stderrRead, &stderrWrite, &security, 0))
        {
            error = L"Pipe creation failed";
            CloseHandle(stdoutRead);
            CloseHandle(stdoutWrite);
            stdoutRead = nullptr;
            stdoutWrite = nullptr;
            return false;
        }

        SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0);
        SetHandleInformation(stderrRead, HANDLE_FLAG_INHERIT, 0);
    }

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);

    if (capture)
    {
        startup.dwFlags = STARTF_USESTDHANDLES;
        startup.hStdOutput = stdoutWrite;
        startup.hStdError = stderrWrite;
        startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    }

    std::wstring commandLine =
        L"cmd.exe /S /C \"" + command + L"\"";

    BOOL ok =
        CreateProcessW(
            nullptr,
            commandLine.data(),
            nullptr,
            nullptr,
            capture,
            CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP,
            nullptr,
            nullptr,
            &startup,
            &processInformation
        );

    if (stdoutWrite) CloseHandle(stdoutWrite);
    if (stderrWrite) CloseHandle(stderrWrite);

    if (!ok)
    {
        error = L"CreateProcess failed with error " + std::to_wstring(GetLastError());

        if (stdoutRead) CloseHandle(stdoutRead);
        if (stderrRead) CloseHandle(stderrRead);

        stdoutRead = nullptr;
        stderrRead = nullptr;
        return false;
    }

    CloseHandle(processInformation.hThread);
    processInformation.hThread = nullptr;
    return true;
}

bool WindowsExecute(
    Runtime&,
    const std::wstring& command,
    unsigned long timeoutMs,
    bool daemon,
    std::wstring& resultJson,
    std::wstring& error
)
{
    if (command.empty())
    {
        error = L"Command is empty";
        return false;
    }

    PROCESS_INFORMATION process{};
    HANDLE stdoutRead = nullptr;
    HANDLE stderrRead = nullptr;

    if (!CreateChildProcess(command, !daemon, process, stdoutRead, stderrRead, error))
        return false;

    HANDLE job = CreateProcessJob(process.hProcess);

    if (!job)
    {
        const DWORD jobError = GetLastError();
        TerminateProcess(process.hProcess, 1);
        WaitForSingleObject(process.hProcess, 5000);
        CloseHandle(process.hProcess);
        if (stdoutRead) CloseHandle(stdoutRead);
        if (stderrRead) CloseHandle(stderrRead);
        error = L"Process Job Object setup failed with error " + std::to_wstring(jobError);
        return false;
    }

    if (daemon)
    {
        std::lock_guard<std::mutex> lock(gBackendMutex);
        gDaemons.push_back({ process.dwProcessId, process.hProcess, job, command });
        resultJson = std::to_wstring(process.dwProcessId);
        return true;
    }

    std::string stdoutBytes;
    std::string stderrBytes;

    std::thread stdoutThread(ReadPipeToString, stdoutRead, std::ref(stdoutBytes));
    std::thread stderrThread(ReadPipeToString, stderrRead, std::ref(stderrBytes));

    DWORD wait = WaitForSingleObject(process.hProcess, timeoutMs);

    if (wait == WAIT_TIMEOUT)
    {
        if (job)
            TerminateJobObject(job, 124);

        TerminateProcess(process.hProcess, 124);
        error = L"Command timed out";
    }

    DWORD exitCode = 0;
    WaitForSingleObject(process.hProcess, INFINITE);
    GetExitCodeProcess(process.hProcess, &exitCode);

    stdoutThread.join();
    stderrThread.join();

    if (job)
        CloseHandle(job);

    CloseHandle(process.hProcess);
    CloseHandle(stdoutRead);
    CloseHandle(stderrRead);

    if (wait == WAIT_TIMEOUT)
        return false;

    resultJson =
        L"[" +
        QuoteJson(Utf8ToWide(stdoutBytes, false)) +
        L"," +
        QuoteJson(Utf8ToWide(stderrBytes, false)) +
        L"," +
        QuoteJson(std::to_wstring(exitCode)) +
        L"]";

    return true;
}

void ReapDaemons()
{
    gDaemons.erase(
        std::remove_if(
            gDaemons.begin(),
            gDaemons.end(),
            [](ManagedDaemon& daemon) {
                DWORD code = STILL_ACTIVE;
                GetExitCodeProcess(daemon.process, &code);

                if (code == STILL_ACTIVE)
                    return false;

                if (daemon.job)
                {
                    CloseHandle(daemon.job);
                    daemon.job = nullptr;
                }

                if (daemon.process)
                {
                    CloseHandle(daemon.process);
                    daemon.process = nullptr;
                }

                return true;
            }
        ),
        gDaemons.end()
    );
}

bool WindowsGetDaemons(
    Runtime&,
    std::wstring& resultJson,
    std::wstring&
)
{
    std::lock_guard<std::mutex> lock(gBackendMutex);
    ReapDaemons();

    resultJson = L"[";

    for (size_t i = 0; i < gDaemons.size(); ++i)
    {
        if (i > 0)
            resultJson += L",";

        resultJson +=
            L"{\"pid\":" +
            std::to_wstring(gDaemons[i].pid) +
            L",\"command\":" +
            QuoteJson(gDaemons[i].command) +
            L",\"running\":true}";
    }

    resultJson += L"]";
    return true;
}

bool WindowsKillDaemon(
    Runtime&,
    unsigned long pid,
    std::wstring& error
)
{
    std::lock_guard<std::mutex> lock(gBackendMutex);
    ReapDaemons();

    auto found =
        std::find_if(
            gDaemons.begin(),
            gDaemons.end(),
            [pid](const ManagedDaemon& daemon) {
                return daemon.pid == pid;
            }
        );

    if (found == gDaemons.end())
    {
        error = L"Managed daemon not found";
        return false;
    }

    bool stopped = false;
    if (found->job)
    {
        if (TerminateJobObject(found->job, 0) && found->process)
            stopped = WaitForSingleObject(found->process, 5000) == WAIT_OBJECT_0;
        CloseHandle(found->job);
        found->job = nullptr;
    }

    if (found->process)
    {
        if (!stopped && !TerminateProcess(found->process, 0))
        {
            if (WaitForSingleObject(found->process, 0) != WAIT_OBJECT_0)
            {
                error = L"Daemon termination failed with error " + std::to_wstring(GetLastError());
                return false;
            }
        }

        if (!stopped)
            WaitForSingleObject(found->process, 5000);
        CloseHandle(found->process);
        found->process = nullptr;
    }

    gDaemons.erase(found);
    return true;
}

bool WindowsOpenExternal(
    Runtime&,
    const std::wstring& target,
    std::wstring& error
)
{
    HINSTANCE result =
        ShellExecuteW(
            nullptr,
            L"open",
            target.c_str(),
            nullptr,
            nullptr,
            SW_SHOWNORMAL
        );

    if (reinterpret_cast<INT_PTR>(result) <= 32)
    {
        error = L"ShellExecute failed";
        return false;
    }

    return true;
}

bool ParseHotkey(
    const std::wstring& shortcut,
    UINT& modifiers,
    UINT& key
)
{
    modifiers = 0;
    key = 0;
    std::wstringstream stream(shortcut);
    std::wstring part;

    while (std::getline(stream, part, L'+'))
    {
        std::transform(part.begin(), part.end(), part.begin(), towupper);

        if (part == L"CTRL" || part == L"CONTROL")
            modifiers |= MOD_CONTROL;
        else if (part == L"ALT")
            modifiers |= MOD_ALT;
        else if (part == L"SHIFT")
            modifiers |= MOD_SHIFT;
        else if (part == L"SUPER" || part == L"WIN" || part == L"WINDOWS")
            modifiers |= MOD_WIN;
        else if (part.length() == 1)
            key = VkKeyScanW(part[0]) & 0xff;
        else if (part[0] == L'F')
        {
            int n = _wtoi(part.substr(1).c_str());
            if (n >= 1 && n <= 24)
                key = VK_F1 + n - 1;
        }
    }

    return key != 0;
}

bool WindowsRegisterHotkey(
    Runtime&,
    const std::wstring& shortcut,
    const std::wstring& eventName,
    std::wstring& error
)
{
    UINT modifiers = 0;
    UINT key = 0;

    if (eventName.empty() || !ParseHotkey(shortcut, modifiers, key))
    {
        error = L"Invalid hotkey";
        return false;
    }

    std::lock_guard<std::mutex> lock(gBackendMutex);

    for (const auto& item : gHotkeys)
    {
        if (item.second == eventName)
        {
            error = L"Hotkey event is already registered";
            return false;
        }
    }

    const int id = gNextHotkeyId++;

    if (!RegisterHotKey(nullptr, id, modifiers | MOD_NOREPEAT, key))
    {
        error = L"RegisterHotKey failed with error " + std::to_wstring(GetLastError());
        return false;
    }

    gHotkeys[id] = eventName;
    return true;
}

}

void InitializeWindowsRuntimeBackends(
    RuntimeFilesystemBackend& filesystem,
    RuntimeCacheBackend& cache,
    RuntimeProcessBackend& process,
    RuntimeUtilityBackend& utilities
)
{
    EnsureApplicationFolders();

    filesystem.readFile = WindowsReadFile;
    filesystem.writeFile = WindowsWriteFile;
    filesystem.removeFile = WindowsRemoveFile;
    filesystem.scanDirectory = WindowsScanDirectory;

    cache.save = WindowsCacheSave;
    cache.get = WindowsCacheGet;
    cache.keys = WindowsCacheKeys;
    cache.remove = WindowsCacheRemove;

    process.execute = WindowsExecute;
    process.getDaemons = WindowsGetDaemons;
    process.killDaemon = WindowsKillDaemon;

    utilities.openExternal = WindowsOpenExternal;
    utilities.registerHotkey = WindowsRegisterHotkey;
}

bool WindowsRuntimeHandleHotkey(
    Runtime& runtime,
    unsigned long hotkeyId
)
{
    std::wstring eventName;

    {
        std::lock_guard<std::mutex> lock(gBackendMutex);
        auto found = gHotkeys.find(static_cast<int>(hotkeyId));

        if (found == gHotkeys.end())
            return false;

        eventName = found->second;
    }

    if (
        !runtime.host ||
        !runtime.host->dispatchBusMessage
    )
    {
        return false;
    }

    std::wstring message =
        L"{\"type\":\"hotkey\",\"event\":" +
        QuoteJson(eventName) +
        L"}";

    return runtime.host->dispatchBusMessage(
        runtime,
        message.c_str()
    );
}

void ShutdownWindowsRuntimeBackends()
{
    std::lock_guard<std::mutex> lock(gBackendMutex);

    for (const auto& item : gHotkeys)
        UnregisterHotKey(nullptr, item.first);

    gHotkeys.clear();

    for (auto& daemon : gDaemons)
    {
        if (daemon.job)
        {
            TerminateJobObject(daemon.job, 0);
            CloseHandle(daemon.job);
            daemon.job = nullptr;
        }

        if (daemon.process)
        {
            DWORD code = STILL_ACTIVE;
            GetExitCodeProcess(daemon.process, &code);

            if (code == STILL_ACTIVE)
                TerminateProcess(daemon.process, 0);

            CloseHandle(daemon.process);
            daemon.process = nullptr;
        }
    }

    gDaemons.clear();
}
