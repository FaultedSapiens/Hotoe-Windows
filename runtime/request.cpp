#include "request.h"

#include <cwctype>
#include <cstdlib>

size_t FindJsonValueStart(
    const std::wstring& json,
    const std::wstring& key
)
{
    const std::wstring token =
        L"\"" + key + L"\"";

    size_t position =
        json.find(token);

    if (position == std::wstring::npos)
        return std::wstring::npos;

    position =
        json.find(
            L':',
            position + token.length()
        );

    if (position == std::wstring::npos)
        return std::wstring::npos;

    ++position;

    while (
        position < json.length() &&
        iswspace(json[position])
    )
    {
        ++position;
    }

    return position;
}

bool RuntimeRequest::GetString(
    const std::wstring& key,
    std::wstring& value
) const
{
    size_t position =
        FindJsonValueStart(
            json,
            key
        );

    if (position == std::wstring::npos)
        return false;

    if (
        position >= json.length() ||
        json[position] != L'"'
    )
    {
        return false;
    }

    ++position;
    value.clear();

    while (position < json.length())
    {
        wchar_t ch =
            json[position++];

        if (ch == L'"')
            return true;

        if (
            ch == L'\\' &&
            position < json.length()
        )
        {
            wchar_t escaped =
                json[position++];

            switch (escaped)
            {
                case L'"':
                case L'\\':
                case L'/':
                    value.push_back(escaped);
                    break;

                case L'b':
                    value.push_back(L'\b');
                    break;

                case L'f':
                    value.push_back(L'\f');
                    break;

                case L'n':
                    value.push_back(L'\n');
                    break;

                case L'r':
                    value.push_back(L'\r');
                    break;

                case L't':
                    value.push_back(L'\t');
                    break;

                default:
                    value.push_back(escaped);
                    break;
            }

            continue;
        }

        value.push_back(ch);
    }

    return false;
}

bool RuntimeRequest::GetBool(
    const std::wstring& key,
    bool& value
) const
{
    size_t position =
        FindJsonValueStart(
            json,
            key
        );

    if (position == std::wstring::npos)
        return false;

    if (json.compare(position, 4, L"true") == 0)
    {
        value = true;
        return true;
    }

    if (json.compare(position, 5, L"false") == 0)
    {
        value = false;
        return true;
    }

    return false;
}

bool RuntimeRequest::GetNumber(
    const std::wstring& key,
    double& value
) const
{
    size_t position =
        FindJsonValueStart(
            json,
            key
        );

    if (position == std::wstring::npos)
        return false;

    try
    {
        size_t consumed = 0;

        value =
            std::stod(
                json.substr(position),
                &consumed
            );

        return consumed > 0;
    }
    catch (...)
    {
        return false;
    }
}

bool RuntimeRequest::GetJsonValue(
    const std::wstring& key,
    std::wstring& value
) const
{
    size_t position =
        FindJsonValueStart(
            json,
            key
        );

    if (position == std::wstring::npos)
        return false;

    return ExtractJsonValue(json, position, value);
}

bool ExtractJsonValue(
    const std::wstring& json,
    size_t startPos,
    std::wstring& value
)
{
    size_t position = startPos;

    while (
        position < json.length() &&
        iswspace(json[position])
    )
    {
        ++position;
    }

    if (position >= json.length())
        return false;

    wchar_t first = json[position];

    if (first == L'"')
    {
        size_t i = position + 1;
        while (i < json.length())
        {
            wchar_t ch = json[i++];
            if (ch == L'"')
            {
                value = json.substr(position, i - position);
                return true;
            }
            if (ch == L'\\' && i < json.length())
            {
                ++i;
            }
        }
        return false;
    }

    if (first == L'{' || first == L'[')
    {
        bool inString = false;
        bool escaped = false;
        int objectDepth = 0;
        int arrayDepth = 0;

        for (size_t i = position; i < json.length(); ++i)
        {
            wchar_t ch = json[i];

            if (inString)
            {
                if (escaped)
                {
                    escaped = false;
                }
                else if (ch == L'\\')
                {
                    escaped = true;
                }
                else if (ch == L'"')
                {
                    inString = false;
                }
                continue;
            }

            if (ch == L'"')
            {
                inString = true;
                continue;
            }

            if (ch == L'{')
                ++objectDepth;
            else if (ch == L'}')
            {
                if (objectDepth == 0)
                    break;

                --objectDepth;

                if (objectDepth == 0 && arrayDepth == 0)
                {
                    value = json.substr(position, i - position + 1);
                    return true;
                }
            }
            else if (ch == L'[')
                ++arrayDepth;
            else if (ch == L']')
            {
                if (arrayDepth == 0)
                    break;

                --arrayDepth;

                if (objectDepth == 0 && arrayDepth == 0)
                {
                    value = json.substr(position, i - position + 1);
                    return true;
                }
            }
        }

        return false;
    }

    if (first == L't' && json.compare(position, 4, L"true") == 0)
    {
        value = L"true";
        return true;
    }

    if (first == L'f' && json.compare(position, 5, L"false") == 0)
    {
        value = L"false";
        return true;
    }

    if (first == L'n' && json.compare(position, 4, L"null") == 0)
    {
        value = L"null";
        return true;
    }

    size_t end = position;
    while (end < json.length())
    {
        wchar_t ch = json[end];
        if (iswspace(ch) || ch == L',' || ch == L'}' || ch == L']')
            break;
        ++end;
    }

    value = json.substr(position, end - position);

    while (!value.empty() && iswspace(value.back()))
        value.pop_back();

    return !value.empty();
}
