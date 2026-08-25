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

    const wchar_t opener =
        json[position];

    if (opener == L'"')
    {
        std::wstring stringValue;

        if (!GetString(key, stringValue))
            return false;

        value = L"\"" + stringValue + L"\"";
        return true;
    }

    if (opener == L'{' || opener == L'[')
    {
        const wchar_t closer =
            opener == L'{' ? L'}' : L']';

        int depth = 0;
        bool inString = false;
        bool escaped = false;

        for (size_t i = position; i < json.length(); ++i)
        {
            wchar_t ch =
                json[i];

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

            if (ch == opener)
                ++depth;

            if (ch == closer)
            {
                --depth;

                if (depth == 0)
                {
                    value =
                        json.substr(
                            position,
                            i - position + 1
                        );

                    return true;
                }
            }
        }

        return false;
    }

    size_t end = position;

    while (
        end < json.length() &&
        json[end] != L',' &&
        json[end] != L'}' &&
        json[end] != L']'
    )
    {
        ++end;
    }

    value =
        json.substr(
            position,
            end - position
        );

    while (
        !value.empty() &&
        iswspace(value.back())
    )
    {
        value.pop_back();
    }

    return !value.empty();
}
