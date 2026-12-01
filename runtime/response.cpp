#include "response.h"

std::wstring EscapeJsonString(
    const std::wstring& value
)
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

std::wstring SerializeResponse(
    const RuntimeResponse& response
)
{
    const std::wstring callId =
        response.callId.empty()
            ? L""
            : L",\"callId\":\"" + EscapeJsonString(response.callId) + L"\"";

    if (response.ok)
    {
        const std::wstring result =
            response.resultIsJson
                ? response.result
                : L"\"" + EscapeJsonString(response.result) + L"\"";

        return
            L"{\"id\":"
            + std::to_wstring(response.id)
            + callId
            + L",\"ok\":true,\"result\":"
            + result
            + L"}";
    }

    return
        L"{\"id\":"
        + std::to_wstring(response.id)
        + callId
        + L",\"ok\":false,\"error\":\""
        + EscapeJsonString(response.error)
        + L"\"}";
}
