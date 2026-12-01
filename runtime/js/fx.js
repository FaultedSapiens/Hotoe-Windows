"use strict";

const transport =
    window.chrome && window.chrome.webview
        ? window.chrome.webview
        : null;

let callCounter = 0;

const pendingPromises =
    new Map();

function emitRuntimeEvent(
    name,
    detail
)
{
    window.dispatchEvent(
        new CustomEvent(
            "fluentx:" + name,
            {
                detail
            }
        )
    );
}

function normalizeInputRegionSugar()
{
    document
        .querySelectorAll("SIR, [SIR]")
        .forEach((node) => {
            node.classList.add(
                "hotoe-input-region-regulator-box"
            );
        });
}

function _postDirect(
    payload
)
{
    if (!transport)
        return;

    transport.postMessage({
        fxAPICall: payload
    });
}

function _callWithPromise(
    action,
    payload = {}
)
{
    if (!transport)
    {
        return Promise.reject(
            new Error("Fluent-X native transport is unavailable")
        );
    }

    const callId =
        "call_" + (++callCounter) + "_" + Math.random().toString(36).substring(2, 9);

    const startedAt =
        performance.now();

    const promise =
        new Promise((resolve, reject) => {
            pendingPromises.set(
                callId,
                {
                    resolve,
                    reject,
                    action,
                    payload,
                    startedAt
                }
            );
        });

    const message =
        {
            fxAPICall: {
                action,
                callId,
                payload
            }
        };

    emitRuntimeEvent(
        "request",
        {
            id: callId,
            method: action,
            params: payload,
            request: message,
            startedAt
        }
    );

    transport.postMessage(message);

    return promise;
}

function _resolvePromise(
    callId,
    error,
    result
)
{
    const pending =
        pendingPromises.get(callId);

    if (!pending)
        return;

    pendingPromises.delete(callId);

    const duration =
        performance.now() - pending.startedAt;

    const ok =
        error === null ||
        error === undefined ||
        error === false ||
        (typeof error === "string" && error === "");

    emitRuntimeEvent(
        "response",
        {
            id: callId,
            method: pending.action,
            params: pending.payload,
            ok,
            result,
            error: ok ? null : error,
            duration
        }
    );

    if (!ok)
    {
        pending.reject(
            error
        );
    }
    else
    {
        pending.resolve(
            result
        );
    }
}

function receive(
    event
)
{
    let message =
        event.data;

    if (typeof message === "string")
    {
        try
        {
            message =
                JSON.parse(message);
        }
        catch
        {
            return;
        }
    }

    if (!message || typeof message !== "object")
        return;

    if (message.callId !== undefined)
    {
        _resolvePromise(
            message.callId,
            message.error || null,
            message.result !== undefined ? message.result : null
        );
    }
}

if (transport)
{
    transport.addEventListener(
        "message",
        receive
    );
}

/* ------------------------------------------------------------
   Direct / Non-Promise Public APIs
------------------------------------------------------------ */

function push(data)
{
    if (!transport)
        return;

    let text;

    if (typeof data === "string")
    {
        text = data;
    }
    else
    {
        try
        {
            text = JSON.stringify(data);
        }
        catch
        {
            text = String(data);
        }
    }

    transport.postMessage(text);
}

function SIRs()
{
    normalizeInputRegionSugar();

    _postDirect({
        RIR: true
    });
}

function CLOSE()
{
    _postDirect({
        CLOSE: true
    });
}

function openExternal(
    uri
)
{
    _postDirect({
        BROWSE: uri
    });
}

function store(
    data,
    key
)
{
    _postDirect({
        STORE: {
            data,
            key
        }
    });
}

/* ------------------------------------------------------------
   Promise-based Public APIs
------------------------------------------------------------ */

function read(
    filePath
)
{
    return _callWithPromise(
        "readFile",
        { filePath }
    );
}

function remove(
    filePath
)
{
    return _callWithPromise(
        "removeFile",
        { filePath }
    );
}

function write(
    filePath,
    content,
    isBase64 = false
)
{
    return _callWithPromise(
        "writeFile",
        {
            filePath,
            content,
            isBase64: Boolean(isBase64)
        }
    );
}

function scan(
    dirPath
)
{
    return _callWithPromise(
        "scanDirectory",
        { dirPath }
    );
}

function exec(
    cmd,
    options = {}
)
{
    const timeout =
        typeof options.timeout === "number"
            ? options.timeout
            : 30000;

    const daemon =
        options.daemon === true;

    return _callWithPromise(
        "execute",
        {
            cmd,
            timeout,
            daemon
        }
    );
}

function hotkey(
    accelerator,
    eventName
)
{
    return _callWithPromise(
        "registerHotkey",
        {
            accelerator,
            eventName
        }
    );
}

function kill(
    id
)
{
    const numericId =
        typeof id === "number" ? id : parseInt(id, 10);

    return _callWithPromise(
        "killDaemon",
        { id: numericId }
    );
}

function getDaemons()
{
    return _callWithPromise(
        "getDaemons",
        {}
    );
}

function toss(
    key
)
{
    return _callWithPromise(
        "deleteFromCache",
        { key }
    );
}

function rob()
{
    return _callWithPromise(
        "getKeyValues",
        {}
    );
}

function grab(
    key
)
{
    return _callWithPromise(
        "getValueFromCache",
        { key }
    );
}

const SIR =
    "hotoe-input-region-regulator-box";

/* ------------------------------------------------------------
   Hotkey event forwarder from busMessage
------------------------------------------------------------ */

window.addEventListener(
    "busMessage",
    (event) => {
        if (typeof event.detail !== "string")
            return;

        try
        {
            const message =
                JSON.parse(event.detail);

            if (
                message &&
                message.type === "hotkey" &&
                typeof message.event === "string"
            )
            {
                window.dispatchEvent(
                    new CustomEvent(
                        message.event,
                        {
                            detail: message
                        }
                    )
                );
            }
        }
        catch
        {
        }
    }
);

/* ------------------------------------------------------------
   Namespace and global registrations
------------------------------------------------------------ */

window.fx =
    window.fx || {};

fx._callWithPromise = _callWithPromise;
fx._resolvePromise = _resolvePromise;

// Canonical public functions on fx
fx.push = push;
fx.SIRs = SIRs;
fx.CLOSE = CLOSE;
fx.read = read;
fx.remove = remove;
fx.write = write;
fx.scan = scan;
fx.openExternal = openExternal;
fx.exec = exec;
fx.hotkey = hotkey;
fx.kill = kill;
fx.getDaemons = getDaemons;
fx.store = store;
fx.toss = toss;
fx.rob = rob;
fx.grab = grab;
fx.SIR = SIR;

// Canonical public functions on window
window.push = push;
window.SIRs = SIRs;
window.CLOSE = CLOSE;
window.read = read;
window.remove = remove;
window.write = write;
window.scan = scan;
window.openExternal = openExternal;
window.exec = exec;
window.hotkey = hotkey;
window.kill = kill;
window.getDaemons = getDaemons;
window.store = store;
window.toss = toss;
window.rob = rob;
window.grab = grab;
window.SIR = SIR;
