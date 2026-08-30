# Windows Hotoe Engine Conformance

This branch is the first representative Windows implementation of the current shared Hotoe API. It is still alpha, but the engine path is now aligned around the shared protocol:

HTML -> `runtime/js/fx.js` -> WebView2 `chrome.webview.postMessage` -> `fxAPICall` dispatcher -> capability wrapper -> `RuntimeHost` backend -> Windows API -> `fx._resolvePromise(callId, error, result)`.

## Build And Run

```bat
build.bat
```

The reference EWA is:

```text
prototypes/09d/execute/hotoe-execute.html
```

It auto-runs the conformance sequence on load and writes `$CACHE/p10d/conformance-result.json` after the runtime checks complete.

## Shared Public API

Implemented public globals:

- `push()`
- `SIRs()`
- `CLOSE()`
- `read()`
- `remove()`
- `write()`
- `scan()`
- `store()`
- `grab()`
- `rob()`
- `toss()`
- `exec()`
- `getDaemons()`
- `kill()`
- `hotkey()`
- `openExternal()`
- `SIR`

`SIR` is `"hotoe-input-region-regulator-box"`. Runtime DOM normalization supports `[SIR]` on elements that already have a class attribute by adding the Hotoe input-region class through `classList`.

## Transport

Direct forms:

- `SIRs()` -> `{ "fxAPICall": { "RIR": true } }`
- `CLOSE()` -> `{ "fxAPICall": { "CLOSE": true } }`
- `openExternal(uri)` -> `{ "fxAPICall": { "BROWSE": uri } }`
- `store(data, key)` -> `{ "fxAPICall": { "STORE": { "data": ..., "key": "..." } } }`

Promise RPC form:

```json
{
  "fxAPICall": {
    "action": "readFile",
    "callId": "call_1",
    "payload": {}
  }
}
```

Completion is delivered through:

```js
fx._resolvePromise(callId, error, result)
```

`push(data)` is not RPC. It posts an ordinary WebView2 message, the native handler forwards it through the IPC bus, and the page receives `window` `busMessage`.

## Canonical Actions

| Public API | Action |
|---|---|
| `read(path)` | `readFile` |
| `remove(path)` | `removeFile` |
| `write(path, content, isBase64)` | `writeFile` |
| `scan(path)` | `scanDirectory` |
| `exec(cmd, { timeout, daemon })` | `execute` |
| `hotkey(accelerator, eventName)` | `registerHotkey` |
| `kill(id)` | `killDaemon` |
| `getDaemons()` | `getDaemons` |
| `grab(key)` | `getValueFromCache` |
| `rob()` | `getKeyValues` |
| `toss(key)` | `deleteFromCache` |

## Windows Backends

IMPLEMENTED:

- Filesystem read/write/remove/scan, path aliases, strict UTF-8 text reads, binary Base64 reads and writes.
- JSON cache store/grab/rob/toss for arbitrary JSON values.
- Process execution with stdout/stderr/exit code, timeout, daemon launch, daemon listing, daemon kill, and process-tree cleanup through Job Objects.
- Utilities for `openExternal()` and global hotkeys.
- IPC bus dispatch for ordinary `push()` messages.

UNAVAILABLE:

- Parser/template features such as `{% LOCAL_BUS_ADDRESS %}`, `focus { ... }`, and `receive { ... }`; these belong upstream of the Windows engine layer.

## Security

IMPLEMENTED:

- Manifest-controlled entry path and application ID validation.
- Trusted WebView message source validation.
- Blocked in-engine external navigation.
- Iframe native API restriction by hiding `window.chrome.webview` outside the top frame.
- Controlled rejection for unknown capabilities and malformed promise calls.

## Reference EWA Coverage

The current EWA exercises:

- `SIRs`
- `push` string and object through real `busMessage`
- text and binary file write/read
- remove and scan
- path aliases
- store, grab, rob, toss
- normal exec, stdout, stderr, exit code, timeout
- daemon exec, getDaemons, kill
- hotkey registration, duplicate hotkey, invalid hotkey
- missing file and cache miss
- unknown capability and malformed `fxAPICall`
- promise resolution and rejection
- iframe native-access restriction

Manual checks:

- Press the registered hotkey and observe the forwarded event.
- Click `openExternal()` and confirm the system handler opens the target.
- Move the pointer through SIR regions and observe `focusEvent`.
- Click `CLOSE()` and confirm clean process exit.

## Verification Status

IMPLEMENTED:

- Canonical Hotoe API transport and capability mapping are implemented in the current tree.

BUILD-VERIFIED:

- Run `build.bat` and confirm `===== BUILD SUCCESS =====`.

RUNTIME-VERIFIED:

- Run the reference EWA and confirm `$CACHE/p10d/conformance-result.json` is written with `"ok": true`.

UNTESTED in automation:

- Human hotkey press delivery.
- Human `openExternal()` system-handler observation.
- Human pointer movement through transparent SIR regions.
- Human close-button observation.
