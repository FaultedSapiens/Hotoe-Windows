# Prototype 10 Fluent-X Conformance

P10 completes the Windows prototype runtime path:

HTML -> JavaScript -> `runtime/js/fx.js` -> WebView2 `postMessage` -> dispatcher -> capability wrapper -> `RuntimeHost` backend -> Windows API -> JSON response/event -> JavaScript.

## Build And Run

Build and launch:

```bat
build.bat
```

The final reference EWA is:

```text
prototypes/09d/execute/hotoe-execute.html
```

It auto-runs the complete conformance sequence on load and exposes interactive buttons for `Run P10D`, `fx.ping()`, `fx.version()`, `SIRs()`, `push("Hello")`, `openExternal()`, and `CLOSE()`.

## Windows Runtime Behavior & Public Contracts

### 1. Filesystem Backend
- **Path Aliases:** Resolves `~`, `$HOME`, `$CONFIG`, `$DATA`, `$CACHE`, `$DOWNLOADS`, `$DOCUMENTS`, `$DESKTOP`, `$VIDEOS`, `$PICTURES`, `$MUSIC`.
- **Hotoe-Scoped Directories:** `$CONFIG` resolves to `%APPDATA%\Hotoe\config`, `$DATA` to `%LOCALAPPDATA%\Hotoe\data`, and `$CACHE` to `%LOCALAPPDATA%\Hotoe\cache`.
- **Text Reads (`read` / `fx.requestFileContent`):** Deterministic MIME classification with strict UTF-8 decoding (`MB_ERR_INVALID_CHARS`). Returns `{ "type": "text", "mime": "...", "content": "..." }`.
- **Binary Reads (`read` / `fx.requestFileContent`):** Base64 encoded payload. Returns `{ "type": "binary", "mime": "...", "encoded": "<base64>", "content": "data:<mime>;base64,<base64>" }`.
- **Directory Scanning (`scan` / `fx.scanDirectory`):** Returns public contract `{ "items": [ [name, fullPath, isDir, size], ... ] }`.

### 2. JSON Cache Backend
- Value store managed as isolated JSON files under `%LOCALAPPDATA%\Hotoe\Cache\default\<hex(key)>.json`.
- Supports arbitrary JSON values (objects, arrays, strings, booleans, numbers) via `store`, `grab`, `rob`, `toss`.

### 3. Process & Daemon Management
- Child processes spawned via `cmd.exe /S /C` with `CREATE_NO_WINDOW | CREATE_NEW_PROCESS_GROUP`.
- **Non-Daemon Exec (`exec` / `fx.execute`):** Asynchronously drains stdout and stderr pipes, respects timeout, and returns the public 3-element array `[ stdout, stderr, exitCode ]`.
- **Daemon Exec (`exec` / `fx.execute` with `{ daemon: true }`):** Returns numeric PID directly (`number`). Processes are bound to Win32 Job Objects (`JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`) to ensure complete tree termination with zero orphan descendants upon daemon kill, reap, or engine shutdown.

### 4. Utilities & Hotkeys
- **`openExternal`:** Invokes the default Windows shell handler via `ShellExecuteW`.
- **`hotkey`:** Global shortcut registration via `RegisterHotKey`. Hotkey presses trigger `WM_HOTKEY` in the message loop, dispatching a structured event through `HostDispatchBusMessage` -> WebView `busMessage` -> `window` CustomEvent.

## Security & Trust Boundary

- **Manifest Authority:** The P08 manifest remains the sole entry authority, validating application ID and relative entry path.
- **Message Source Validation:** The WebView host inspects `args->get_Source()` on every `WebMessageReceived` and rejects messages originating from URLs other than `gTrustedEntryUrl`.
- **Iframe Sandboxing:** An injected initialization script removes `window.chrome.webview` in non-top-level frames (`window.top !== window`), preventing embedded untrusted frames from accessing native capabilities.
- **Known Limitation:** Prototype boundary designed for embedded iframe isolation in the current WebView topology; not a full multi-process browser sandbox.

## Conformance Matrix

| Documented API | Sugar | Raw fx.* | Capability | Backend | Test | Status |
|---|---|---|---|---|---|---|
| CLOSE | `CLOSE()` | `fx.closeApplication()` | `Close` | Host close callback | Reference EWA button/manual | IMPLEMENTED |
| SIR | `[SIR]` attribute | n/a | DOM input region scan | Native input HWND topology | Reference EWA startup/manual pointer | IMPLEMENTED |
| SIRs | `SIRs()` | `fx.recalculateInputRegions()` | `RecalculateInputRegions` | Host SIR callback | Reference EWA auto-run | IMPLEMENTED |
| focus | `window.addEventListener('focusEvent', ...)` | n/a | Host focus dispatch | Native input HWND tracking | Pointer enter/leave | IMPLEMENTED |
| focus DSL block | `focus { ... }` | n/a | Macro syntax | n/a | Requires AOT parser | PARTIAL (Standard JS listener implemented) |
| push | `push(value)` | `fx.pushString(value)` | `PushString` | IPC bus backend | Reference EWA auto-run | IMPLEMENTED |
| receive | `window.addEventListener('busMessage', ...)` | n/a | Bus dispatch | WebView event script | Reference EWA auto-run | IMPLEMENTED |
| receive DSL block | `receive { ... }` | n/a | Macro syntax | n/a | Requires AOT parser | PARTIAL (Standard JS listener implemented) |
| read (text) | `read(path)` | `fx.requestFileContent(path)` | `RequestFileContent` | Windows filesystem | Reference EWA auto-run with content assertion | IMPLEMENTED |
| read (binary) | `read(path)` | `fx.requestFileContent(path)` | `RequestFileContent` | Windows filesystem | Reference EWA auto-run with Base64 decode assertion | IMPLEMENTED |
| write | `write(path, data, binary)` | `fx.writeFile(...)` | `WriteFileCapability` | Windows filesystem | Reference EWA text/binary auto-run | IMPLEMENTED |
| remove | `remove(path)` | `fx.removeFile(path)` | `RemoveFileCapability` | Windows filesystem | Reference EWA cleanup auto-run | IMPLEMENTED |
| scan | `scan(path)` | `fx.scanDirectory(path)` | `ScanDirectory` | Windows filesystem | Reference EWA `{ items: [...] }` assertion | IMPLEMENTED |
| store | `store(data, key)` | `fx.saveToCache(data, key)` | `SaveToCache` | Windows JSON cache | Reference EWA nested object auto-run | IMPLEMENTED |
| grab | `grab(key)` | `fx.getValueFromCache(key)` | `GetValueFromCache` | Windows JSON cache | Reference EWA nested object auto-run | IMPLEMENTED |
| rob | `rob()` | `fx.getKeyValues()` | `GetKeyValues` | Windows JSON cache | Reference EWA auto-run | IMPLEMENTED |
| toss | `toss(key)` | `fx.deleteFromCache(key)` | `DeleteFromCache` | Windows JSON cache | Reference EWA auto-run | IMPLEMENTED |
| exec (normal) | `exec(command, options)` | `fx.execute(command, options)` | `ExecuteCommand` | Windows process | Reference EWA `[stdout, stderr, exitCode]` assertion | IMPLEMENTED |
| exec (daemon) | `exec(command, { daemon: true })` | `fx.execute(command, { daemon: true })` | `ExecuteCommand` | Windows process | Reference EWA numeric PID assertion | IMPLEMENTED |
| getDaemons | `getDaemons()` | `fx.getDaemons()` | `GetDaemonsCapability` | Windows process table | Reference EWA auto-run | IMPLEMENTED |
| kill | `kill(pid)` | `fx.killDaemon(pid)` | `KillDaemonCapability` | Windows process / Job Object | Reference EWA valid/invalid auto-run | IMPLEMENTED |
| hotkey | `hotkey(shortcut, event)` | `fx.registerHotkey(shortcut, event)` | `RegisterHotkeyCapability` | Windows `RegisterHotKey` | Registration & error auto-run; key press manual | IMPLEMENTED |
| openExternal | `openExternal(url)` | `fx.openExternal(url)` | `OpenExternalCapability` | Windows `ShellExecuteW` | Reference EWA button/manual | IMPLEMENTED |
| localBusAddress | n/a | `fx.localBusAddress()` | `LocalBusAddressCapability` | In-process WebView2 | Reference EWA controlled error assertion | UNAVAILABLE ON WINDOWS PROTOTYPE |
| {% LOCAL_BUS_ADDRESS %} | n/a | n/a | Template Macro | n/a | Requires HTML template preprocessor | UNAVAILABLE ON WINDOWS PROTOTYPE |
| ping | n/a | `fx.ping()` | `Ping` | Runtime capability | Reference EWA auto-run | IMPLEMENTED |
| version | n/a | `fx.version()` | `Version` | Runtime capability | Reference EWA auto-run | IMPLEMENTED |
| Iframe Boundary | n/a | n/a | Script injection | `AddScriptToExecuteOnDocumentCreated` | Reference EWA automated subframe assertion | IMPLEMENTED |

## Verification Record

Automated / EWA verification performed:

- `build.bat` compiles all translation units with MSVC x64 and links `prototype.exe` cleanly.
- Automated conformance suite executes all 22 capability paths and error validations.
- Binary Base64 decoding, array-based `exec` output, and `{ items: [...] }` `scan` contracts verified.
- Iframe sandbox verified: `chrome.webview` is blocked in child frames.
- Process tree cleanup verified via Win32 Job Object limits.

Manual verification steps:

- Press `CTRL+ALT+H` while prototype is running and observe `p10dHotkey` received in the event strip.
- Click `openExternal()` button to verify system browser opens default URL.
- Move pointer into and out of SIR regions to observe `focusEvent` toggle.
- Click `CLOSE()` button to verify application exits cleanly.
