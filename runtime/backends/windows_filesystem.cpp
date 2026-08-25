#include "../filesystem/backend.h"
#include "../runtime.h"

#include <windows.h>
#include <shlobj.h>
#include <cctype>
#include <algorithm>
#include <sstream>
#include <fstream>

// ============================================================
// Path Resolution
// ============================================================

std::wstring ResolvePath(const std::wstring& path)
{
    if (path.empty())
        return path;

    std::wstring resolved = path;

    // Handle ~ (user home directory)
    if (resolved[0] == L'~')
    {
        wchar_t* userProfile = nullptr;
        size_t size = 0;
        
        if (_wdupenv_s(&userProfile, &size, L"USERPROFILE") == 0 && userProfile)
        {
            resolved = std::wstring(userProfile) + resolved.substr(1);
            free(userProfile);
        }
        return resolved;
    }

    // Handle $VARIABLE shortcuts
    if (resolved[0] == L'$')
    {
        size_t endVar = resolved.find(L'/');
        if (endVar == std::wstring::npos)
            endVar = resolved.find(L'\\');
        if (endVar == std::wstring::npos)
            endVar = resolved.length();

        std::wstring varName = resolved.substr(1, endVar - 1);
        std::wstring remainder = (endVar < resolved.length()) ? resolved.substr(endVar + 1) : L"";

        wchar_t path_buf[MAX_PATH]{};
        std::wstring baseDir;

        if (varName == L"HOME" || varName == L"USERPROFILE")
        {
            wchar_t* userProfile = nullptr;
            size_t size = 0;
            if (_wdupenv_s(&userProfile, &size, L"USERPROFILE") == 0 && userProfile)
            {
                baseDir = std::wstring(userProfile);
                free(userProfile);
            }
        }
        else if (varName == L"DOWNLOADS")
        {
            if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_DOWNLOADS, nullptr, 0, path_buf)))
                baseDir = std::wstring(path_buf);
        }
        else if (varName == L"DOCUMENTS")
        {
            if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_MYDOCUMENTS, nullptr, 0, path_buf)))
                baseDir = std::wstring(path_buf);
        }
        else if (varName == L"DESKTOP")
        {
            if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_DESKTOP, nullptr, 0, path_buf)))
                baseDir = std::wstring(path_buf);
        }
        else if (varName == L"VIDEOS")
        {
            if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_MYVIDEO, nullptr, 0, path_buf)))
                baseDir = std::wstring(path_buf);
        }
        else if (varName == L"PICTURES")
        {
            if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_MYPICTURES, nullptr, 0, path_buf)))
                baseDir = std::wstring(path_buf);
        }
        else if (varName == L"MUSIC")
        {
            if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_MYMUSIC, nullptr, 0, path_buf)))
                baseDir = std::wstring(path_buf);
        }
        else if (varName == L"CONFIG" || varName == L"DATA" || varName == L"CACHE")
        {
            // Use LocalAppData for these
            if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, path_buf)))
            {
                baseDir = std::wstring(path_buf);
                if (varName == L"CONFIG")
                    baseDir += L"\\Hotoe\\config";
                else if (varName == L"DATA")
                    baseDir += L"\\Hotoe\\data";
                else if (varName == L"CACHE")
                    baseDir += L"\\Hotoe\\cache";
            }
        }

        if (!baseDir.empty())
        {
            resolved = baseDir;
            if (!remainder.empty())
            {
                resolved += L"\\";
                resolved += remainder;
            }
            return resolved;
        }
    }

    return resolved;
}

// ============================================================
// MIME Type Detection
// ============================================================

std::wstring DetectMimeType(const std::wstring& filePath)
{
    size_t dotPos = filePath.rfind(L'.');
    if (dotPos == std::wstring::npos)
        return L"application/octet-stream";

    std::wstring ext = filePath.substr(dotPos);

    // Convert to lowercase
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](wchar_t c) { return std::towlower(c); });

    if (ext == L".txt") return L"text/plain";
    if (ext == L".json") return L"application/json";
    if (ext == L".html") return L"text/html";
    if (ext == L".htm") return L"text/html";
    if (ext == L".css") return L"text/css";
    if (ext == L".js") return L"text/javascript";
    if (ext == L".xml") return L"application/xml";
    if (ext == L".md") return L"text/markdown";
    if (ext == L".csv") return L"text/csv";
    if (ext == L".pdf") return L"application/pdf";
    if (ext == L".png") return L"image/png";
    if (ext == L".jpg" || ext == L".jpeg") return L"image/jpeg";
    if (ext == L".gif") return L"image/gif";
    if (ext == L".webp") return L"image/webp";
    if (ext == L".svg") return L"image/svg+xml";
    if (ext == L".mp3") return L"audio/mpeg";
    if (ext == L".mp4") return L"video/mp4";
    if (ext == L".zip") return L"application/zip";

    return L"application/octet-stream";
}

// ============================================================
// Base64 Encoding
// ============================================================

std::string Base64Encode(const unsigned char* data, size_t length)
{
    static constexpr const char* base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::string encoded;
    int i = 0;

    while (i < static_cast<int>(length))
    {
        unsigned char b1 = data[i++];
        unsigned char b2 = (i < static_cast<int>(length)) ? data[i++] : 0;
        unsigned char b3 = (i < static_cast<int>(length)) ? data[i++] : 0;

        unsigned int triplet = (b1 << 16) + (b2 << 8) + b3;

        encoded += base64_chars[(triplet >> 18) & 0x3F];
        encoded += base64_chars[(triplet >> 12) & 0x3F];
        encoded += (i - 1 < static_cast<int>(length)) ? base64_chars[(triplet >> 6) & 0x3F] : '=';
        encoded += (i < static_cast<int>(length)) ? base64_chars[triplet & 0x3F] : '=';
    }

    return encoded;
}

// ============================================================
// JSON String Escaping
// ============================================================

std::wstring EscapeJsonString(const std::wstring& value)
{
    std::wstring escaped;

    for (wchar_t ch : value)
    {
        switch (ch)
        {
            case L'"':
                escaped += L"\\\"";
                break;

            case L'\\':
                escaped += L"\\\\";
                break;

            case L'\b':
                escaped += L"\\b";
                break;

            case L'\f':
                escaped += L"\\f";
                break;

            case L'\n':
                escaped += L"\\n";
                break;

            case L'\r':
                escaped += L"\\r";
                break;

            case L'\t':
                escaped += L"\\t";
                break;

            default:
                escaped.push_back(ch);
                break;
        }
    }

    return escaped;
}

// ============================================================
// Backend Implementation: ReadFile
// ============================================================

bool BackendReadFile(
    Runtime&,
    const std::wstring& path,
    std::wstring& resultJson
)
{
    std::wstring resolvedPath = ResolvePath(path);

    // Check file existence and attributes
    DWORD attributes = GetFileAttributesW(resolvedPath.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES)
        return false;

    if (attributes & FILE_ATTRIBUTE_DIRECTORY)
        return false;

    // Try to read as text first
    std::ifstream file(resolvedPath, std::ios::binary);
    if (!file)
        return false;

    file.seekg(0, std::ios::end);
    size_t fileSize = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);

    // Arbitrary text threshold: 1MB
    bool treatAsText = fileSize < 1048576;

    if (treatAsText)
    {
        // Try to read as UTF-8/ANSI text
        std::string content;
        content.resize(fileSize);
        file.read(&content[0], fileSize);

        // Check if content is valid text (no excessive null bytes)
        int nullCount = 0;
        for (auto ch : content)
            if (ch == '\0') nullCount++;

        if (nullCount * 10 > static_cast<int>(fileSize))
            treatAsText = false; // Too many nulls, treat as binary
    }

    file.close();

    if (treatAsText)
    {
        // Read as text
        std::wifstream textFile(resolvedPath);
        if (!textFile)
            return false;

        std::wstringstream buffer;
        buffer << textFile.rdbuf();
        std::wstring content = buffer.str();

        std::wstring mimeType = DetectMimeType(resolvedPath);

        // Build JSON response
        resultJson = L"{\"type\":\"text\",\"mime\":\"" +
            EscapeJsonString(mimeType) +
            L"\",\"content\":\"" +
            EscapeJsonString(content) +
            L"\"}";

        return true;
    }

    // Read as binary
    file.open(resolvedPath, std::ios::binary);
    if (!file)
        return false;

    file.seekg(0, std::ios::end);
    fileSize = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);

    std::vector<unsigned char> binaryData(fileSize);
    file.read(reinterpret_cast<char*>(binaryData.data()), fileSize);
    file.close();

    // Encode as base64
    std::string encoded = Base64Encode(binaryData.data(), fileSize);

    // Convert to wstring
    std::wstring encodedW(encoded.begin(), encoded.end());

    // Build data URI
    std::wstring mimeType = DetectMimeType(resolvedPath);
    std::wstring dataUri = L"data:" + mimeType + L";base64," + encodedW;

    // Build JSON response
    resultJson = L"{\"type\":\"binary\",\"mime\":\"" +
        EscapeJsonString(mimeType) +
        L"\",\"encoded\":\"" +
        EscapeJsonString(encodedW) +
        L"\",\"content\":\"" +
        EscapeJsonString(dataUri) +
        L"\"}";

    return true;
}

// ============================================================
// Backend Implementation: WriteFile
// ============================================================

bool BackendWriteFile(
    Runtime&,
    const std::wstring& path,
    const std::wstring& data,
    bool binary,
    std::wstring& error
)
{
    std::wstring resolvedPath = ResolvePath(path);

    // Verify path is not a directory
    DWORD attributes = GetFileAttributesW(resolvedPath.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY))
    {
        error = L"Path is a directory";
        return false;
    }

    if (binary)
    {
        // Assume data is base64-encoded
        // Decode and write as binary

        // Simple base64 decoding
        static constexpr const char base64_index[] =
            "\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff"
            "\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff"
            "\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\xff\x3e\xff\xff\xff\x3f"
            "\x34\x35\x36\x37\x38\x39\x3a\x3b\x3c\x3d\xff\xff\xff\xff\xff\xff"
            "\xff\x00\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e"
            "\x0f\x10\x11\x12\x13\x14\x15\x16\x17\x18\x19\xff\xff\xff\xff\xff"
            "\xff\x1a\x1b\x1c\x1d\x1e\x1f\x20\x21\x22\x23\x24\x25\x26\x27\x28"
            "\x29\x2a\x2b\x2c\x2d\x2e\x2f\x30\x31\x32\x33\xff\xff\xff\xff\xff";

        std::vector<unsigned char> decoded;
        size_t i = 0;

        // Convert wstring to string for base64 decoding
        std::string dataStr(data.begin(), data.end());

        while (i < dataStr.length())
        {
            unsigned char b1 = base64_index[static_cast<unsigned char>(dataStr[i++])];
            if (b1 == 0xff) continue;

            unsigned char b2 = (i < dataStr.length()) ? base64_index[static_cast<unsigned char>(dataStr[i++])] : 0;
            if (b2 == 0xff) continue;

            unsigned char b3 = (i < dataStr.length()) ? base64_index[static_cast<unsigned char>(dataStr[i++])] : 0;
            unsigned char b4 = (i < dataStr.length()) ? base64_index[static_cast<unsigned char>(dataStr[i++])] : 0;

            decoded.push_back((b1 << 2) | (b2 >> 4));

            if (b3 != 0xff)
            {
                decoded.push_back(((b2 & 0x0f) << 4) | (b3 >> 2));

                if (b4 != 0xff)
                    decoded.push_back(((b3 & 0x03) << 6) | b4);
            }
        }

        // Write binary file
        std::ofstream file(resolvedPath, std::ios::binary);
        if (!file)
        {
            error = L"Cannot create file";
            return false;
        }

        file.write(reinterpret_cast<const char*>(decoded.data()), decoded.size());
        file.close();

        return true;
    }
    else
    {
        // Write as UTF-16 text
        std::wofstream file(resolvedPath);
        if (!file)
        {
            error = L"Cannot create file";
            return false;
        }

        file << data;
        file.close();

        return true;
    }
}

// ============================================================
// Backend Implementation: RemoveFile
// ============================================================

bool BackendRemoveFile(
    Runtime&,
    const std::wstring& path,
    std::wstring& error
)
{
    std::wstring resolvedPath = ResolvePath(path);

    DWORD attributes = GetFileAttributesW(resolvedPath.c_str());

    if (attributes == INVALID_FILE_ATTRIBUTES)
    {
        error = L"File not found";
        return false;
    }

    if (attributes & FILE_ATTRIBUTE_DIRECTORY)
    {
        error = L"Path is a directory";
        return false;
    }

    if (!DeleteFileW(resolvedPath.c_str()))
    {
        DWORD lastError = GetLastError();

        if (lastError == ERROR_ACCESS_DENIED)
            error = L"Permission denied";
        else if (lastError == ERROR_FILE_NOT_FOUND)
            error = L"File not found";
        else
            error = L"Failed to delete file";

        return false;
    }

    return true;
}

// ============================================================
// Backend Implementation: ScanDirectory
// ============================================================

bool BackendScanDirectory(
    Runtime&,
    const std::wstring& path,
    std::wstring& resultJson
)
{
    std::wstring resolvedPath = ResolvePath(path);

    DWORD attributes = GetFileAttributesW(resolvedPath.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY))
        return false;

    // Ensure path ends with backslash for pattern
    if (!resolvedPath.empty() && resolvedPath.back() != L'\\' && resolvedPath.back() != L'/')
        resolvedPath += L'\\';

    WIN32_FIND_DATAW findData;
    HANDLE findHandle = FindFirstFileW((resolvedPath + L"*").c_str(), &findData);

    if (findHandle == INVALID_HANDLE_VALUE)
        return false;

    std::wstring json = L"[";
    bool first = true;

    do
    {
        // Skip . and ..
        if (wcscmp(findData.cFileName, L".") == 0 || wcscmp(findData.cFileName, L"..") == 0)
            continue;

        if (!first) json += L",";
        first = false;

        bool isDir = (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        unsigned long long fileSize = (static_cast<unsigned long long>(findData.nFileSizeHigh) << 32) | findData.nFileSizeLow;

        // Construct item: [name, path, isDir, size]
        json += L"[";
        json += L"\"" + EscapeJsonString(std::wstring(findData.cFileName)) + L"\",";
        json += L"\"" + EscapeJsonString(resolvedPath + findData.cFileName) + L"\",";
        json += isDir ? L"true" : L"false";
        json += L",";
        json += std::to_wstring(fileSize);
        json += L"]";

    } while (FindNextFileW(findHandle, &findData));

    FindClose(findHandle);

    json += L"]";
    resultJson = json;

    return true;
}

// ============================================================
// Backend Structure Initialization
// ============================================================

RuntimeFilesystemBackend gWindowsFilesystemBackend =
{
    .readFile = BackendReadFile,
    .writeFile = BackendWriteFile,
    .removeFile = BackendRemoveFile,
    .scanDirectory = BackendScanDirectory
};
