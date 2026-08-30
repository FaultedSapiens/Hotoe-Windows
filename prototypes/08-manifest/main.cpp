#include <windows.h>
#include <windowsx.h>      // GET_X_LPARAM, GET_Y_LPARAM
#include <dcomp.h>
#include "../../runtime/request.h"
#include "../../runtime/response.h"
#include "../../runtime/runtime.h"
#include "../../runtime/dispatcher.h"
#include "../../runtime/ipc/backend.h"
#include "../../runtime/ipc/bus.h"
#include "../../runtime/cache/cache.h"
#include "../../runtime/utilities/utilities.h"
#include "../../runtime/ipc/message.h"
#include "../../runtime/filesystem/backend.h"
#include "../../runtime/cache/backend.h"
#include "../../runtime/process/backend.h"
#include "../../runtime/process/process.h"
#include "../../runtime/utilities/backend.h"
#include "../../runtime/windows_backend.h"
#include <WebView2.h>
#include <wrl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <wincrypt.h>
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <vector>          // std::vector
#include <unordered_map>
#include <algorithm>
#include <cmath>           // floor, ceil, isfinite

using namespace Microsoft::WRL;

// Forward declaration: used by geometry helpers below.
void Log(const char* text);


// ============================================================
// Configuration
// ============================================================

constexpr wchar_t VISUAL_CLASS[] =
   L"HotoeP7AVisual";

constexpr wchar_t INPUT_CLASS[] =
    L"HotoeP7AInput";

#ifndef HOTOE_PROTOTYPE_NAME
#define HOTOE_PROTOTYPE_NAME "Hotoe Prototype 08A"
#endif

#ifndef HOTOE_PROTOTYPE_DIR
#define HOTOE_PROTOTYPE_DIR L"prototypes/08-manifest"
#endif

// ============================================================
// HWNDs / P6F1 dynamic native topology
// ============================================================
struct Manifest
{
    std::wstring id;

    bool debug = false;

    std::wstring entry;
};

Manifest gManifest;
Runtime gRuntime;
RuntimeHost gRuntimeHost;
RuntimeIpcBackend gRuntimeIpcBackend;
RuntimeFilesystemBackend gRuntimeFilesystemBackend;
RuntimeCacheBackend gRuntimeCacheBackend;
RuntimeProcessBackend gRuntimeProcessBackend;
RuntimeUtilityBackend gRuntimeUtilityBackend;

struct InputPiece
{
    HWND hwnd = nullptr;
    bool trackingMouse = false;
    int sirId = -1;
    int pieceId = -1;
    long long generation = -1;
};

std::vector<InputPiece> gInputPieces;

HWND gVisualWindow = nullptr;
HINSTANCE gInstance = nullptr;
long long gSirGeneration = 0;

int InputIndex(HWND hwnd)
{
    for (size_t i = 0; i < gInputPieces.size(); ++i)
        if (gInputPieces[i].hwnd == hwnd)
            return static_cast<int>(i);

    return -1;
}

HWND EnsureInputPiece(int pieceIndex)
{
    if (pieceIndex < 0)
        return nullptr;

    while (static_cast<int>(gInputPieces.size()) <= pieceIndex)
    {
        InputPiece piece{};

        piece.hwnd =
            CreateWindowExW(
                WS_EX_NOACTIVATE |
                WS_EX_TOOLWINDOW |
                WS_EX_TOPMOST,
                INPUT_CLASS,
                L"Hotoe P7A Input Piece",
                WS_POPUP,
                0, 0, 1, 1,
                nullptr,
                nullptr,
                gInstance,
                nullptr
            );

        if (!piece.hwnd)
        {
            Log("P7A Create dynamic input HWND FAILED");
            return nullptr;
        }

        ShowWindow(piece.hwnd, SW_HIDE);
        gInputPieces.push_back(piece);
    }

    return gInputPieces[pieceIndex].hwnd;
}

void HideAllInputPieces()
{
    for (auto& piece : gInputPieces)
    {
        if (piece.hwnd)
            ShowWindow(piece.hwnd, SW_HIDE);

        piece.sirId = -1;
        piece.pieceId = -1;
        piece.trackingMouse = false;
    }
}

// ============================================================
// D3 geometry model
// ============================================================

struct CssRect
{
    double left;
    double top;
    double right;
    double bottom;
};

struct NativeRect
{
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
};


/*
    Coordinate transform:

        T : R^2_css -> R^2_input

    D3 hypothesis H0:

        T = I

    We deliberately do NOT multiply by devicePixelRatio.

    D3 will experimentally determine whether CSS coordinates
    already coincide with the coordinate space used by
    SetWindowPos for our input HWND.
*/
POINTF TransformCssPoint(
    double x,
    double y
)
{
    POINTF p{};

    p.x = static_cast<FLOAT>(x);
    p.y = static_cast<FLOAT>(y);

    return p;
}


/*
    Q : continuous transformed rectangle
        -> discrete Win32 rectangle

    Outward quantization:

        L_native = floor(L)
        T_native = floor(T)
        R_native = ceil(R)
        B_native = ceil(B)

    Therefore:

        Q(T(S_css)) contains T(S_css)

    rather than accidentally shrinking the interactive set.
*/
NativeRect CssToNativeRect(
    const CssRect& css
)
{
    POINTF p0 =
        TransformCssPoint(
            css.left,
            css.top
        );

    POINTF p1 =
        TransformCssPoint(
            css.right,
            css.bottom
        );

    NativeRect native{};

    native.left =
        static_cast<LONG>(
            std::floor(p0.x)
        );

    native.top =
        static_cast<LONG>(
            std::floor(p0.y)
        );

    native.right =
        static_cast<LONG>(
            std::ceil(p1.x)
        );

    native.bottom =
        static_cast<LONG>(
            std::ceil(p1.y)
        );

    return native;
}


bool ApplyNativeInputPiece(
    int slot,
    int sirId,
    int pieceId,
    long long generation,
    const NativeRect& region,
    bool active = true
)
{
    HWND hwnd = EnsureInputPiece(slot);

    if (!hwnd)
        return false;

    InputPiece& piece = gInputPieces[slot];

    piece.sirId = sirId;
    piece.pieceId = pieceId;
    piece.generation = generation;

    if (!active)
    {
        ShowWindow(hwnd, SW_HIDE);
        return true;
    }

    const LONG width = region.right - region.left;
    const LONG height = region.bottom - region.top;

    if (width <= 0 || height <= 0)
    {
        ShowWindow(hwnd, SW_HIDE);
        return false;
    }

    return
        SetWindowPos(
            hwnd,
            HWND_TOPMOST,
            region.left,
            region.top,
            width,
            height,
            SWP_NOACTIVATE | SWP_SHOWWINDOW
        ) != FALSE;
}


// ============================================================
// DirectComposition
// ============================================================

ComPtr<IDCompositionDevice>
    gDCompDevice;

ComPtr<IDCompositionTarget>
    gDCompTarget;

ComPtr<IDCompositionVisual>
    gRootVisual;

ComPtr<IDCompositionVisual>
    gWebViewVisual;


// ============================================================
// WebView2
// ============================================================

ComPtr<ICoreWebView2CompositionController>
    gCompositionController;

ComPtr<ICoreWebView2Controller>
    gWebViewController;

ComPtr<ICoreWebView2>
    gWebView;

std::wstring gTrustedEntryUrl;

bool DispatchRuntimeFocusEvent(
    bool focused
);

bool HostCloseApplication(
    Runtime& runtime
);

bool HostRecalculateInputRegions(
    Runtime& runtime
);

bool HostDispatchFocusEvent(
    Runtime& runtime,
    bool focused
);

bool HostDispatchBusMessage(
    Runtime& runtime,
    const wchar_t* data
);

bool HostIpcPushString(
    Runtime& runtime,
    const RuntimeIpcMessage& message
);


// ============================================================
// Logging
// ============================================================

void Log(const char* text)
{
    std::cout
        << text
        << '\n';
}


void LogHR(
    const char* operation,
    HRESULT hr
)
{
    std::cout
        << operation
        << " HRESULT=0x"
        << std::hex
        << static_cast<unsigned long>(hr)
        << std::dec
        << '\n';
}


// ============================================================
// Mouse conversion
// ============================================================

COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS
GetMouseKeys(WPARAM wParam)
{
    UINT32 keys =
        COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_NONE;

    if (wParam & MK_LBUTTON)
        keys |=
            COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_LEFT_BUTTON;

    if (wParam & MK_RBUTTON)
        keys |=
            COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_RIGHT_BUTTON;

    if (wParam & MK_MBUTTON)
        keys |=
            COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_MIDDLE_BUTTON;

    if (wParam & MK_SHIFT)
        keys |=
            COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_SHIFT;

    if (wParam & MK_CONTROL)
        keys |=
            COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS_CONTROL;

    return static_cast<
        COREWEBVIEW2_MOUSE_EVENT_VIRTUAL_KEYS
    >(keys);
}


// ============================================================
// INPUT HWND -> WEBVIEW coordinate conversion
// ============================================================

POINT InputPointToWebView(
    HWND inputHwnd,
    LPARAM lParam
)
{
    /*
        lParam is relative to the small input HWND.

        Convert:

            input client
                 ↓
            screen
                 ↓
            visual client

        The WebView occupies the fullscreen visual HWND,
        therefore visual-client coordinates are WebView
        coordinates.
    */

    POINT point{
        GET_X_LPARAM(lParam),
        GET_Y_LPARAM(lParam)
    };

    ClientToScreen(
        inputHwnd,
        &point
    );

    ScreenToClient(
        gVisualWindow,
        &point
    );

    return point;
}


// ============================================================
// Send input into WebView2
// ============================================================

void SendMouseToWebView(
    HWND inputHwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
)
{
    if (!gCompositionController)
        return;


    COREWEBVIEW2_MOUSE_EVENT_KIND kind;


    switch (message)
    {
        case WM_MOUSEMOVE:

            kind =
                COREWEBVIEW2_MOUSE_EVENT_KIND_MOVE;

            break;


        case WM_LBUTTONDOWN:

            kind =
                COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_DOWN;

            break;


        case WM_LBUTTONUP:

            kind =
                COREWEBVIEW2_MOUSE_EVENT_KIND_LEFT_BUTTON_UP;

            break;


        case WM_RBUTTONDOWN:

            kind =
                COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_DOWN;

            break;


        case WM_RBUTTONUP:

            kind =
                COREWEBVIEW2_MOUSE_EVENT_KIND_RIGHT_BUTTON_UP;

            break;


        case WM_MBUTTONDOWN:

            kind =
                COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_DOWN;

            break;


        case WM_MBUTTONUP:

            kind =
                COREWEBVIEW2_MOUSE_EVENT_KIND_MIDDLE_BUTTON_UP;

            break;


        default:
            return;
    }


    POINT point =
        InputPointToWebView(
            inputHwnd,
            lParam
        );


    HRESULT hr =
        gCompositionController
            ->SendMouseInput(
                kind,
                GetMouseKeys(wParam),
                0,
                point
            );


    if (FAILED(hr))
    {
        LogHR(
            "SendMouseInput FAILED",
            hr
        );
    }
}


// ============================================================
// Visual HWND
// ============================================================

LRESULT CALLBACK VisualProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
)
{
    switch (msg)
    {
        case WM_MOUSEACTIVATE:

            return MA_NOACTIVATE;


        case WM_ERASEBKGND:

            return 1;


        case WM_DESTROY:

            return 0;
    }


    return DefWindowProcW(
        hwnd,
        msg,
        wParam,
        lParam
    );
}


// ============================================================
// Input HWND
// ============================================================

LRESULT CALLBACK InputProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
)
{
    const int inputIndex = InputIndex(hwnd);

    switch (msg)
    {
        case WM_MOUSEMOVE:
{
    if (inputIndex >= 0 && !gInputPieces[inputIndex].trackingMouse)
    {
        TRACKMOUSEEVENT tme{};

        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hwnd;

        if (TrackMouseEvent(&tme))
        {
            gInputPieces[inputIndex].trackingMouse = true;
            DispatchRuntimeFocusEvent(true);
            Log("TRACE  p(t) entered S_native   :: membership 0 -> 1");
        }
        else
        {
            Log("TrackMouseEvent FAILED");
        }
    }

    SendMouseToWebView(
        hwnd,
        msg,
        wParam,
        lParam
    );

    return 0;
}


case WM_MOUSELEAVE:
{
    if (inputIndex >= 0) gInputPieces[inputIndex].trackingMouse = false;

    DispatchRuntimeFocusEvent(false);
    Log("TRACE  p(t) left S_native      :: membership 1 -> 0");

    return 0;
}

        case WM_LBUTTONDOWN:
        {
            Log(
                "TRACE  MOUSE_1 : DOWN   | p(t) in S_native"
            );


            SetCapture(
                hwnd
            );


            SendMouseToWebView(
                hwnd,
                msg,
                wParam,
                lParam
            );


            return 0;
        }


        case WM_LBUTTONUP:
        {
            Log(
                "TRACE  MOUSE_1 : UP     | p(t) in S_native"
            );


            SendMouseToWebView(
                hwnd,
                msg,
                wParam,
                lParam
            );


            if (
                GetCapture() ==
                hwnd
            )
            {
                ReleaseCapture();
            }


            return 0;
        }


        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
        {
            SendMouseToWebView(
                hwnd,
                msg,
                wParam,
                lParam
            );


            return 0;
        }


        case WM_MOUSEACTIVATE:
        {
            /*
                P7A remains pointer-only.

                Focus/keyboard comes later.
            */

            return MA_NOACTIVATE;
        }


        case WM_ERASEBKGND:

            return 1;


        case WM_DESTROY:

            return 0;
    }


    return DefWindowProcW(
        hwnd,
        msg,
        wParam,
        lParam
    );
}


// ============================================================
// Window classes
// ============================================================

bool RegisterClasses(
    HINSTANCE instance
)
{
    WNDCLASSW visual{};

    visual.lpfnWndProc =
        VisualProc;

    visual.hInstance =
        instance;

    visual.lpszClassName =
        VISUAL_CLASS;

    visual.hCursor =
        LoadCursorW(
            nullptr,
            IDC_ARROW
        );

    visual.hbrBackground =
        nullptr;


    if (!RegisterClassW(
            &visual
        ))
    {
        Log(
            "Visual RegisterClass FAILED"
        );

        return false;
    }


    WNDCLASSW input{};

    input.lpfnWndProc =
        InputProc;

    input.hInstance =
        instance;

    input.lpszClassName =
        INPUT_CLASS;

    input.hCursor =
        LoadCursorW(
            nullptr,
            IDC_HAND
        );

    input.hbrBackground =
        nullptr;


    if (!RegisterClassW(
            &input
        ))
    {
        Log(
            "Input RegisterClass FAILED"
        );

        return false;
    }


    return true;
}


// ============================================================
// Visual surface
// ============================================================

bool CreateVisualWindow(
    HINSTANCE instance
)
{
    const int width =
        GetSystemMetrics(
            SM_CXSCREEN
        );

    const int height =
        GetSystemMetrics(
            SM_CYSCREEN
        );


    /*
        This is the critical P7A experiment:

        DirectComposition target
                    +
        layered / transparent HWND
    */

    gVisualWindow =
        CreateWindowExW(
            WS_EX_LAYERED |
            WS_EX_TRANSPARENT |
            WS_EX_NOACTIVATE |
            WS_EX_TOOLWINDOW |
            WS_EX_TOPMOST,

            VISUAL_CLASS,

            L"Hotoe P7A Visual",

            WS_POPUP,

            0,
            0,
            width,
            height,

            nullptr,
            nullptr,
            instance,
            nullptr
        );


    if (!gVisualWindow)
    {
        Log(
            "Create visual HWND FAILED"
        );

        return false;
    }


    /*
        P7A click-through mechanism.

        Black is the color key.

        DirectComposition/WebView content is then
        composed onto this HWND.
    */

    if (!SetLayeredWindowAttributes(
            gVisualWindow,
            RGB(0, 0, 0),
            255,
            LWA_COLORKEY
        ))
    {
        Log(
            "SetLayeredWindowAttributes FAILED"
        );

        return false;
    }


    ShowWindow(
        gVisualWindow,
        SW_SHOWNOACTIVATE
    );


    Log(
        "Visual HWND created"
    );


    return true;
}


// ============================================================
// Input surface
// ============================================================

bool CreateInputWindow(
    HINSTANCE instance
)
{
    gInstance = instance;

    /*
        P7A no longer allocates exactly four HWNDs.

        Native topology is materialized lazily from the current
        rectangular decomposition of the DOM interaction set.
    */

    gInputPieces.clear();

    Log("P7A native input-surface pool ready");
    return true;
}


// ============================================================
// DirectComposition
// ============================================================

bool InitializeComposition()
{
    HRESULT hr =
        DCompositionCreateDevice(
            nullptr,

            __uuidof(
                IDCompositionDevice
            ),

            reinterpret_cast<void**>(
                gDCompDevice
                    .GetAddressOf()
            )
        );


    if (FAILED(hr))
    {
        LogHR(
            "DCompositionCreateDevice",
            hr
        );

        return false;
    }


    Log(
        "DComp device created"
    );


    hr =
        gDCompDevice
            ->CreateTargetForHwnd(
                gVisualWindow,
                TRUE,
                &gDCompTarget
            );


    if (FAILED(hr))
    {
        LogHR(
            "CreateTargetForHwnd",
            hr
        );

        return false;
    }


    /*
        Microsoft explicitly permits the composition
        target HWND to be a layered window.
    */


    hr =
        gDCompDevice
            ->CreateVisual(
                &gRootVisual
            );


    if (FAILED(hr))
    {
        LogHR(
            "Create root visual",
            hr
        );

        return false;
    }


    hr =
        gDCompDevice
            ->CreateVisual(
                &gWebViewVisual
            );


    if (FAILED(hr))
    {
        LogHR(
            "Create WebView visual",
            hr
        );

        return false;
    }


    hr =
        gRootVisual
            ->AddVisual(
                gWebViewVisual.Get(),
                TRUE,
                nullptr
            );


    if (FAILED(hr))
    {
        LogHR(
            "AddVisual",
            hr
        );

        return false;
    }


    hr =
        gDCompTarget
            ->SetRoot(
                gRootVisual.Get()
            );


    if (FAILED(hr))
    {
        LogHR(
            "SetRoot",
            hr
        );

        return false;
    }


    hr =
        gDCompDevice
            ->Commit();


    if (FAILED(hr))
    {
        LogHR(
            "Initial Commit",
            hr
        );

        return false;
    }


    Log(
        "DirectComposition ready"
    );


    return true;
}


// ============================================================
// WebView2
// ============================================================

// ============================================================
// D3 minimal geometry-message parser
// ============================================================

bool ExtractJsonNumber(
    const std::wstring& json,
    const std::wstring& key,
    double& value
)
{
    const std::wstring token =
        L"\"" + key + L"\"";

    size_t position =
        json.find(token);

    if (position == std::wstring::npos)
        return false;

    position =
        json.find(
            L':',
            position + token.length()
        );

    if (position == std::wstring::npos)
        return false;

    ++position;

    while (
        position < json.length() &&
        (
            json[position] == L' ' ||
            json[position] == L'\t' ||
            json[position] == L'\r' ||
            json[position] == L'\n'
        )
    )
    {
        ++position;
    }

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

bool ExtractJsonString(
    const std::wstring& json,
    const std::wstring& key,
    std::wstring& value
)
{
    const std::wstring token =
        L"\"" + key + L"\"";

    size_t position =
        json.find(token);

    if (position == std::wstring::npos)
        return false;

    position =
        json.find(
            L':',
            position + token.length()
        );

    if (position == std::wstring::npos)
        return false;

    ++position;

    while (
        position < json.length() &&
        iswspace(json[position])
    )
    {
        ++position;
    }

    if (
        position >= json.length() ||
        json[position] != L'"'
    )
    {
        return false;
    }

    ++position;

    size_t end =
        json.find(
            L'"',
            position
        );

    if (end == std::wstring::npos)
        return false;

    value =
        json.substr(
            position,
            end - position
        );

    return true;
}

bool ExtractJsonBool(
    const std::wstring& json,
    const std::wstring& key,
    bool& value
)
{
    const std::wstring token =
        L"\"" + key + L"\"";

    size_t position =
        json.find(token);

    if (position == std::wstring::npos)
        return false;

    position =
        json.find(
            L':',
            position + token.length()
        );

    if (position == std::wstring::npos)
        return false;

    ++position;

    while (
        position < json.length() &&
        iswspace(json[position])
    )
    {
        ++position;
    }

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

std::wstring ReadTextFile(
    const wchar_t* path
)
{
    std::wifstream file(path);

    if (!file)
        return L"";

    std::wstringstream buffer;

    buffer << file.rdbuf();

    return buffer.str();
}
bool LoadManifest(
    Manifest& manifest
)
{
    

    std::wstring json =
        ReadTextFile(
            HOTOE_PROTOTYPE_DIR L"/manifest.json"
        );

        

    if (json.empty())
    {
        Log("Failed to load manifest.");
        return false;
    }

    manifest.id.clear();
manifest.entry.clear();
manifest.debug = false;

if (
    !ExtractJsonBool(
        json,
        L"debug",
        manifest.debug
    )
)
{
    Log("Manifest missing debug.");
    return false;
}

if (!ExtractJsonString(json, L"id", manifest.id))
{
    Log("Manifest missing id.");
    return false;
}

if (
    !ExtractJsonString(
        json,
        L"entry",
        manifest.entry
    )
)
{
    Log("Manifest error: Missing \"entry\".");
    return false;
}

std::wstring entryPath =
    std::wstring(HOTOE_PROTOTYPE_DIR) +
    L"/" +
    manifest.entry;

DWORD attributes =
    GetFileAttributesW(
        entryPath.c_str()
    );

if (
    attributes == INVALID_FILE_ATTRIBUTES ||
    (attributes & FILE_ATTRIBUTE_DIRECTORY)
)
{
    std::wcout
        << L"Manifest error:\n"
        << L"Entry file not found:\n"
        << entryPath
        << std::endl;

    return false;
}

return true;
}

bool ParseInteractiveRegionSnapshot(
    const std::wstring& regionJson,
    CssRect& region
)
{
    double left = 0.0;
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;

    if (
        !ExtractJsonNumber(regionJson, L"left", left) ||
        !ExtractJsonNumber(regionJson, L"top", top) ||
        !ExtractJsonNumber(regionJson, L"right", right) ||
        !ExtractJsonNumber(regionJson, L"bottom", bottom)
    )
    {
        return false;
    }

    if (
        !std::isfinite(left) ||
        !std::isfinite(top) ||
        !std::isfinite(right) ||
        !std::isfinite(bottom) ||
        right <= left ||
        bottom <= top
    )
    {
        return false;
    }

    region.left = left;
    region.top = top;
    region.right = right;
    region.bottom = bottom;

    return true;
}

std::wstring FileUrlFromPath(
    const std::wstring& path
)
{
    wchar_t fullPath[MAX_PATH]{};

    DWORD length =
        GetFullPathNameW(
            path.c_str(),
            MAX_PATH,
            fullPath,
            nullptr
        );

    if (length == 0 || length >= MAX_PATH)
        return L"";

    std::wstring url =
        L"file:///" + std::wstring(fullPath);

    std::replace(
        url.begin(),
        url.end(),
        L'\\',
        L'/'
    );

    return url;
}

void ApplyInputRegionSnapshot(
    const std::wstring& snapshotJson
)
{
    HideAllInputPieces();

    int slot = 0;
    size_t cursor = 0;
    const long long generation =
        ++gSirGeneration;

    while (cursor < snapshotJson.length())
    {
        size_t begin =
            snapshotJson.find(
                L'{',
                cursor
            );

        if (begin == std::wstring::npos)
            break;

        size_t end =
            snapshotJson.find(
                L'}',
                begin
            );

        if (end == std::wstring::npos)
            break;

        const std::wstring objectJson =
            snapshotJson.substr(
                begin,
                end - begin + 1
            );

        CssRect css{};

        if (ParseInteractiveRegionSnapshot(objectJson, css))
        {
            double sirId = 0.0;
            double pieceId = 0.0;

            ExtractJsonNumber(
                objectJson,
                L"sirId",
                sirId
            );

            ExtractJsonNumber(
                objectJson,
                L"pieceId",
                pieceId
            );

            ApplyNativeInputPiece(
                slot,
                static_cast<int>(sirId),
                static_cast<int>(pieceId),
                generation,
                CssToNativeRect(css),
                true
            );

            ++slot;
        }

        cursor =
            end + 1;
    }

    std::cout
        << "SIR snapshot applied: "
        << slot
        << " native pieces"
        << std::endl;
}

bool HostCloseApplication(
    Runtime&
)
{
    PostQuitMessage(0);
    return true;
}

bool HostRecalculateInputRegions(
    Runtime&
)
{
    if (!gWebView)
        return false;

    static const wchar_t script[] =
        LR"JS(
(() => {
    const nodes = Array.from(
        document.querySelectorAll("[SIR], .hotoe-input-region-regulator-box")
    );

    return nodes.flatMap((node, sirId) => {
        node.classList.add("hotoe-input-region-regulator-box");

        return Array.from(node.getClientRects())
            .map((rect, pieceId) => ({
                type: "region-piece",
                sirId,
                pieceId,
                left: rect.left,
                top: rect.top,
                right: rect.right,
                bottom: rect.bottom
            }))
            .filter((rect) =>
                Number.isFinite(rect.left) &&
                Number.isFinite(rect.top) &&
                Number.isFinite(rect.right) &&
                Number.isFinite(rect.bottom) &&
                rect.right > rect.left &&
                rect.bottom > rect.top
            );
    });
})()
)JS";

    HRESULT hr =
        gWebView->ExecuteScript(
            script,
            Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
                [](
                    HRESULT errorCode,
                    LPCWSTR resultObjectAsJson
                ) -> HRESULT
                {
                    if (FAILED(errorCode) || !resultObjectAsJson)
                    {
                        LogHR(
                            "SIR ExecuteScript",
                            errorCode
                        );

                        return S_OK;
                    }

                    ApplyInputRegionSnapshot(
                        resultObjectAsJson
                    );

                    return S_OK;
                }
            ).Get()
        );

    return SUCCEEDED(hr);
}

bool HostDispatchFocusEvent(
    Runtime&,
    bool focused
)
{
    if (!gWebView)
        return false;

    const std::wstring script =
        L"window.dispatchEvent(new CustomEvent(\"focusEvent\", { detail: " +
        std::wstring(focused ? L"true" : L"false") +
        L" }));";

    HRESULT hr =
        gWebView->ExecuteScript(
            script.c_str(),
            nullptr
        );

    return SUCCEEDED(hr);
}

std::wstring ToJavaScriptStringLiteral(
    const std::wstring& value
)
{
    std::wstring literal =
        L"\"";

    for (wchar_t ch : value)
    {
        switch (ch)
        {
            case L'\\':
                literal += L"\\\\";
                break;

            case L'"':
                literal += L"\\\"";
                break;

            case L'\n':
                literal += L"\\n";
                break;

            case L'\r':
                literal += L"\\r";
                break;

            case L'\t':
                literal += L"\\t";
                break;

            default:
                literal.push_back(ch);
                break;
        }
    }

    literal += L"\"";

    return literal;
}

bool HostDispatchBusMessage(
    Runtime&,
    const wchar_t* data
)
{
    if (!gWebView)
        return false;

    const std::wstring detail =
        data
            ? std::wstring(data)
            : L"";

    const std::wstring script =
        L"window.dispatchEvent(new CustomEvent(\"busMessage\", { detail: " +
        ToJavaScriptStringLiteral(detail) +
        L" }));";

    HRESULT hr =
        gWebView->ExecuteScript(
            script.c_str(),
            nullptr
        );

    return SUCCEEDED(hr);
}

bool HostIpcPushString(
    Runtime& runtime,
    const RuntimeIpcMessage& message
)
{
    if (
        !runtime.host ||
        !runtime.host->dispatchBusMessage
    )
    {
        return false;
    }

    return runtime.host->dispatchBusMessage(
        runtime,
        message.data.c_str()
    );
}

bool DispatchRuntimeFocusEvent(
    bool focused
)
{
    if (
        !gRuntime.host ||
        !gRuntime.host->dispatchFocusEvent
    )
    {
        return false;
    }

    return gRuntime.host->dispatchFocusEvent(
        gRuntime,
        focused
    );
}


HRESULT InitializeWebView()
{
    Log("Loading manifest...");

    if (!LoadManifest(gManifest))
    {
        return E_FAIL;
    }

    gRuntime.manifest = &gManifest;
    gRuntime.host = &gRuntimeHost;

    std::wcout
        << L"\n========== Hotoe ==========\n"
        << L"Application : "
        << gManifest.id
        << L"\n"

        << L"Debug       : "
        << (gManifest.debug ? L"true" : L"false")
        << L"\n"

        << L"Entry       : "
        << gManifest.entry
        << L"\n"

        << L"===========================\n";
    return
        CreateCoreWebView2EnvironmentWithOptions(
            nullptr,
            nullptr,
            nullptr,

            Callback<
                ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler
            >(
                [](
                    HRESULT result,
                    ICoreWebView2Environment* environment
                ) -> HRESULT
                {
                    if (
                        FAILED(result) ||
                        !environment
                    )
                    {
                        LogHR(
                            "WebView environment",
                            result
                        );

                        return result;
                    }


                    Log(
                        "WebView2 environment created"
                    );


                    ComPtr<
                        ICoreWebView2Environment3
                    > environment3;


                    HRESULT hr =
                        environment
                            ->QueryInterface(
                                IID_PPV_ARGS(
                                    &environment3
                                )
                            );


                    if (
                        FAILED(hr) ||
                        !environment3
                    )
                    {
                        LogHR(
                            "Environment3",
                            hr
                        );

                        return hr;
                    }


                    return environment3
                        ->CreateCoreWebView2CompositionController(
                            gVisualWindow,

                            Callback<
                                ICoreWebView2CreateCoreWebView2CompositionControllerCompletedHandler
                            >(
                                [](
                                    HRESULT result,
                                    ICoreWebView2CompositionController*
                                        controller
                                ) -> HRESULT
                                {
                                    if (
                                        FAILED(result) ||
                                        !controller
                                    )
                                    {
                                        LogHR(
                                            "CompositionController",
                                            result
                                        );

                                        return result;
                                    }


                                    gCompositionController =
                                        controller;


                                    Log(
                                        "CompositionController created"
                                    );


                                    HRESULT hr =
                                        gCompositionController.As(
                                            &gWebViewController
                                        );


                                    if (FAILED(hr))
                                        return hr;


                                    hr =
                                        gWebViewController
                                            ->get_CoreWebView2(
                                                &gWebView
                                            );
                                        
                                            ComPtr<ICoreWebView2Settings> settings;

                                    hr =
                                        gWebView->get_Settings(
                                            &settings
                                        );

                                    if (FAILED(hr))
                                        return hr;

                                    hr =
                                        settings->put_AreDevToolsEnabled(
                                            gManifest.debug
                                        );

                                    if (FAILED(hr))
                                        return hr;

                                    if (FAILED(hr))
                                        return hr;




                                    EventRegistrationToken webMessageToken{};



hr = gWebView->add_WebMessageReceived(

    Callback<ICoreWebView2WebMessageReceivedEventHandler>(

        [](ICoreWebView2* sender,
           ICoreWebView2WebMessageReceivedEventArgs* args)
        -> HRESULT
        {

            LPWSTR source = nullptr;

            if (FAILED(args->get_Source(&source)) || !source)
            {
                sender->PostWebMessageAsJson(
                    L"{\"id\":0,\"ok\":false,\"error\":\"Untrusted message source\"}"
                );

                return S_OK;
            }

            if (source)
            {
                std::wstring sourceUrl(source);
                CoTaskMemFree(source);

                if (
                    !gTrustedEntryUrl.empty() &&
                    sourceUrl != gTrustedEntryUrl
                )
                {
                    sender->PostWebMessageAsJson(
                        L"{\"id\":0,\"ok\":false,\"error\":\"Untrusted message source\"}"
                    );

                    return S_OK;
                }
            }

            LPWSTR rawJson = nullptr;

            if (FAILED(args->get_WebMessageAsJson(&rawJson)) || !rawJson)
            {
                sender->PostWebMessageAsJson(
                    L"{\"id\":0,\"ok\":false,\"error\":\"Malformed runtime message\"}"
                );

                return S_OK;
            }

            std::wstring json(rawJson);

            std::wcout
                << L"RX <-- "
                << json
                << std::endl;

            CoTaskMemFree(rawJson);

            /* ------------------------------------------------------------
               Check if message contains fxAPICall
            ------------------------------------------------------------ */
            size_t fxApiPos =
                FindJsonValueStart(json, L"fxAPICall");

            if (fxApiPos == std::wstring::npos)
{
    /*
        Ordinary WebView2 message (NOT fxAPICall).

        get_WebMessageAsJson() returns a JSON representation of the posted value.
        For postMessage("Hello"), json is `"Hello"` (JSON string literal).
        For postMessage({a:1}), json is `"{\"a\":1}"` (JSON-encoded JSON string).

        Decode the outer JSON string, then try to parse the inner as JSON.
        If inner is valid JSON object/array, forward it; otherwise forward the string.
    */

    std::wstring data = json;

    if (
        !data.empty() &&
        data.front() == L'"' &&
        data.back() == L'"'
    )
    {
        std::wstring decoded;
        size_t pos = 0;
        while (pos < data.length() && iswspace(data[pos])) ++pos;
        if (pos < data.length() && data[pos] == L'"')
        {
            size_t i = pos + 1;
            std::wstring unescaped;
            while (i < data.length())
            {
                wchar_t ch = data[i++];
                if (ch == L'"')
                {
                    decoded = unescaped;
                    break;
                }
                if (ch == L'\\' && i < data.length())
                {
                    wchar_t esc = data[i++];
                    switch (esc)
                    {
                        case L'"': unescaped.push_back(L'"'); break;
                        case L'\\': unescaped.push_back(L'\\'); break;
                        case L'/': unescaped.push_back(L'/'); break;
                        case L'b': unescaped.push_back(L'\b'); break;
                        case L'f': unescaped.push_back(L'\f'); break;
                        case L'n': unescaped.push_back(L'\n'); break;
                        case L'r': unescaped.push_back(L'\r'); break;
                        case L't': unescaped.push_back(L'\t'); break;
                        default: unescaped.push_back(esc); break;
                    }
                }
                else
                {
                    unescaped.push_back(ch);
                }
            }
            data = decoded;
        }

        if (
            !data.empty() &&
            (data.front() == L'{' || data.front() == L'[')
        )
        {
            std::wstring test;
            if (ExtractJsonValue(data, 0, test))
            {
                // data is valid JSON object/array, keep it as-is
            }
            else
            {
                // Not valid JSON object/array, forward as string
            }
        }
    }

    PushStringToBus(
        gRuntime,
        data
    );

    return S_OK;
}

            /* ------------------------------------------------------------
               Extract the fxAPICall inner object for parsing.
               Wire format: { "fxAPICall": { ...inner... } }
            ------------------------------------------------------------ */
            std::wstring fxApiCallJson;
            if (!ExtractJsonValue(json, fxApiPos, fxApiCallJson))
            {
                sender->PostWebMessageAsJson(
                    L"{\"id\":0,\"ok\":false,\"error\":\"Malformed fxAPICall object\"}"
                );
                return S_OK;
            }

            /* ------------------------------------------------------------
               Direct / Non-Promise Forms (parsed from fxAPICall inner object):
               1. { "RIR": true }
               2. { "CLOSE": true }
               3. { "BROWSE": "..." }
               4. { "STORE": { "data": ..., "key": "..." } }
            ------------------------------------------------------------ */

            bool rir = false;
            if (ExtractJsonBool(fxApiCallJson, L"RIR", rir) && rir)
            {
                if (gRuntimeHost.recalculateInputRegions)
                {
                    gRuntimeHost.recalculateInputRegions(gRuntime);
                }
                return S_OK;
            }

            bool close = false;
            if (ExtractJsonBool(fxApiCallJson, L"CLOSE", close) && close)
            {
                if (gRuntimeHost.closeApplication)
                {
                    gRuntimeHost.closeApplication(gRuntime);
                }
                return S_OK;
            }

            std::wstring browseTarget;
            if (ExtractJsonString(fxApiCallJson, L"BROWSE", browseTarget))
            {
                std::wstring error;
                RuntimeOpenExternal(gRuntime, browseTarget, error);
                return S_OK;
            }

            size_t storePos =
                FindJsonValueStart(fxApiCallJson, L"STORE");

            if (storePos != std::wstring::npos)
            {
                std::wstring storeObjectJson;
                if (ExtractJsonValue(fxApiCallJson, storePos, storeObjectJson))
                {
                    std::wstring key;
                    std::wstring dataJson;
                    ExtractJsonString(storeObjectJson, L"key", key);

                    RuntimeRequest req{};
                    req.json = storeObjectJson;
                    req.GetJsonValue(L"data", dataJson);

                    if (!key.empty() && !dataJson.empty())
                    {
                        std::wstring error;
                        RuntimeCacheSave(gRuntime, key, dataJson, error);
                    }
                }
                return S_OK;
            }

            /* ------------------------------------------------------------
               Promise Form (parsed from fxAPICall inner object):
               {
                   "action": "...",
                   "callId": "...",
                   "payload": { ... }
               }
            ------------------------------------------------------------ */

            std::wstring action;
            ExtractJsonString(fxApiCallJson, L"action", action);

            std::wstring callId;
            if (!ExtractJsonString(fxApiCallJson, L"callId", callId))
            {
                double callIdNumber = 0.0;
                if (ExtractJsonNumber(fxApiCallJson, L"callId", callIdNumber))
                {
                    callId = std::to_wstring(static_cast<long long>(callIdNumber));
                }
            }

            if (callId.empty())
            {
                double idNumber = 0.0;
                if (ExtractJsonNumber(fxApiCallJson, L"id", idNumber))
                {
                    callId = std::to_wstring(static_cast<long long>(idNumber));
                }
            }

            if (action.empty())
            {
                ExtractJsonString(fxApiCallJson, L"method", action);
            }

            std::wstring payloadJson;
            RuntimeRequest request{};
            request.id = 0;
            request.callId = callId;
            request.capability = action;
            request.json = fxApiCallJson;

            if (action.empty() || callId.empty())
            {
                if (!callId.empty())
                {
                    std::wstring script =
                        L"if (window.fx && window.fx._resolvePromise) { window.fx._resolvePromise(" +
                        ToJavaScriptStringLiteral(callId) +
                        L", \"Malformed fxAPICall\", null); }";

                    sender->ExecuteScript(
                        script.c_str(),
                        nullptr
                    );
                }
                return S_OK;
            }

            if (request.GetJsonValue(L"payload", payloadJson))
            {
                request.json = payloadJson;
            }

            RuntimeResponse response =
                InvokeCapability(
                    gRuntime,
                    request
                );

            std::wstring errorJs;
            std::wstring resultJs;

            if (response.ok)
            {
                errorJs = L"null";
                if (response.resultIsJson)
                {
                    resultJs =
                        response.result.empty()
                            ? L"null"
                            : response.result;
                }
                else
                {
                    resultJs =
                        ToJavaScriptStringLiteral(response.result);
                }
            }
            else
            {
                std::wstring err =
                    response.error.empty()
                        ? L"Capability invocation failed"
                        : response.error;

                errorJs =
                    ToJavaScriptStringLiteral(err);

                resultJs = L"null";
            }

            std::wstring script =
                L"if (window.fx && window.fx._resolvePromise) { window.fx._resolvePromise(" +
                ToJavaScriptStringLiteral(callId) + L", " +
                errorJs + L", " +
                resultJs + L"); }";

            sender->ExecuteScript(
                script.c_str(),
                nullptr
            );

            std::wcout
                << L"TX --> resolvePromise("
                << callId
                << L", "
                << (response.ok ? L"ok" : response.error)
                << L")"
                << std::endl;

            return S_OK;

        }

    ).Get(),

    &webMessageToken

);
                                    // ------------------------
                                    // Transparent WebView
                                    // ------------------------

                                    ComPtr<
                                        ICoreWebView2Controller2
                                    > controller2;


                                    if (
                                        SUCCEEDED(
                                            gWebViewController.As(
                                                &controller2
                                            )
                                        )
                                    )
                                    {
                                        COREWEBVIEW2_COLOR transparent{
                                            0,
                                            0,
                                            0,
                                            0
                                        };


                                        controller2
                                            ->put_DefaultBackgroundColor(
                                                transparent
                                            );
                                    }

                                    gWebView->AddScriptToExecuteOnDocumentCreated(
                                        LR"JS(
(() => {
    if (window.top === window)
        return;

    try {
        if (window.chrome) {
            Object.defineProperty(
                window.chrome,
                "webview",
                {
                    value: undefined,
                    configurable: false
                }
            );
        }
    } catch {
    }
})();
)JS",
                                        nullptr
                                    );


                                    // ------------------------
                                    // Full visual bounds
                                    // ------------------------

                                    RECT bounds{};

                                    GetClientRect(
                                        gVisualWindow,
                                        &bounds
                                    );


                                    hr =
                                        gWebViewController
                                            ->put_Bounds(
                                                bounds
                                            );


                                    if (FAILED(hr))
                                        return hr;


                                    // ------------------------
                                    // Connect WebView2 tree
                                    // ------------------------

                                    hr =
                                        gCompositionController
                                            ->put_RootVisualTarget(
                                                gWebViewVisual.Get()
                                            );


                                    if (FAILED(hr))
                                    {
                                        LogHR(
                                            "RootVisualTarget",
                                            hr
                                        );

                                        return hr;
                                    }


                                    hr =
                                        gDCompDevice
                                            ->Commit();


                                    if (FAILED(hr))
                                        return hr;


                                    Log(
                                        "WebView attached to DComp"
                                    );


                                    // ------------------------
                                    // Navigate
                                    // ------------------------

                                    
const std::wstring url =
    FileUrlFromPath(
        std::wstring(HOTOE_PROTOTYPE_DIR) +
        L"/" +
        gManifest.entry
    );

if (url.empty())
{
    Log("Navigation URL build failed");
    return E_FAIL;
}

gTrustedEntryUrl = url;

hr =
    gWebView->Navigate(
        url.c_str()
    );

if (FAILED(hr))
{
    LogHR(
        "Navigate",
        hr
    );

    return hr;
}

Log(
    "Navigation started"
);

return S_OK;
                                }
                            ).Get()
                        );
                }
            ).Get()
        );
}


// ============================================================
// Main
// ============================================================

int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE,
    LPSTR,
    int
)
{
    AllocConsole();

    

    FILE* fp = nullptr;


    freopen_s(
        &fp,
        "CONOUT$",
        "w",
        stdout
    );


    Log(
        "========================================"
    );

    Log(
    HOTOE_PROTOTYPE_NAME
);

Log(
    "Application Manifest Runtime"
);

    Log(
        "========================================"
    );


    HRESULT com =
        CoInitializeEx(
            nullptr,
            COINIT_APARTMENTTHREADED
        );


    if (FAILED(com))
    {
        LogHR(
            "CoInitializeEx",
            com
        );

        return 1;
    }


    if (!RegisterClasses(instance))
        return 1;


    if (!CreateVisualWindow(instance))
        return 1;


    /*
        Establish composition BEFORE WebView2.
    */

    if (!InitializeComposition())
        return 1;


    /*
        P8A input surface.
    */

    if (!CreateInputWindow(instance))
        return 1;

    gRuntimeHost.closeApplication =
        HostCloseApplication;

    gRuntimeHost.recalculateInputRegions =
        HostRecalculateInputRegions;

    gRuntimeHost.dispatchFocusEvent =
        HostDispatchFocusEvent;

    gRuntimeHost.dispatchBusMessage =
        HostDispatchBusMessage;

    gRuntimeIpcBackend.pushString =
        HostIpcPushString;

    gRuntimeHost.ipcBackend =
        &gRuntimeIpcBackend;

    InitializeWindowsRuntimeBackends(
        gRuntimeFilesystemBackend,
        gRuntimeCacheBackend,
        gRuntimeProcessBackend,
        gRuntimeUtilityBackend
    );

    gRuntimeHost.filesystemBackend =
        &gRuntimeFilesystemBackend;

    gRuntimeHost.cacheBackend =
        &gRuntimeCacheBackend;

    gRuntimeHost.processBackend =
        &gRuntimeProcessBackend;

    gRuntimeHost.utilityBackend =
        &gRuntimeUtilityBackend;



    HRESULT hr =
        InitializeWebView();

    if (FAILED(hr))
    {
        LogHR(
            "InitializeWebView immediate",
            hr
        );

        return 1;
    }

if (gManifest.debug)
{
    BOOL ok =
        RegisterHotKey(
            nullptr,
            1,
            0,
            VK_F7
        );

    std::cout
        << "RegisterHotKey = "
        << ok
        << std::endl;

    if (!ok)
    {
        std::cout
            << "GetLastError = "
            << GetLastError()
            << std::endl;
    }
}

   Log(
    "P8A initialization requested"
);


    MSG msg{};

while (true)
{
    BOOL result =
        GetMessageW(
            &msg,
            nullptr,
            0,
            0
        );

    if (result <= 0)
        break;

    if (
        msg.message == WM_HOTKEY &&
        WindowsRuntimeHandleHotkey(
            gRuntime,
            static_cast<unsigned long>(msg.wParam)
        )
    )
    {
        continue;
    }

    if (
        msg.message == WM_HOTKEY &&
        msg.wParam == 1
    )
    {
        Log("F7 pressed.");
        ExitProcess(0);
    }

    TranslateMessage(
        &msg
    );

    DispatchMessageW(
        &msg
    );
}

if (gManifest.debug)
{
    UnregisterHotKey(
        nullptr,
        1
    );
}

ShutdownWindowsRuntimeBackends();

CoUninitialize();

return 0;
}
