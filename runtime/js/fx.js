"use strict";

const transport =
    window.chrome && window.chrome.webview
        ? window.chrome.webview
        : null;

let nextRequestId = 1;

const pendingRequests =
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
        .querySelectorAll("[SIR]")
        .forEach((node) => {
            node.classList.add(
                "hotoe-input-region-regulator-box"
            );
        });
}

function receive(
    event
)
{
    let message =
        event.data || {};

    if (typeof message === "string")
    {
        try
        {
            message =
                JSON.parse(message);
        }
        catch
        {
            message = {};
        }
    }

    const pending =
        pendingRequests.get(
            message.id
        );

    if (!pending)
        return;

    pendingRequests.delete(message.id);

    const duration =
        performance.now() - pending.startedAt;

    emitRuntimeEvent(
        "response",
        {
            id: message.id,
            method: pending.method,
            params: pending.params,
            ok: message.ok !== false,
            result: message.result,
            error: message.error,
            duration,
            response: message
        }
    );

    if (message.ok === false)
    {
        pending.reject(
            message.error
        );

        return;
    }

    pending.resolve(
        message.result
    );
}

if (transport)
{
    transport.addEventListener(
        "message",
        receive
    );
}

function invoke(
    method,
    params = {}
)
{
    if (!transport)
    {
        return Promise.reject(
            new Error("Fluent-X native transport is unavailable")
        );
    }

    const id =
        nextRequestId++;

    const request =
        {
            id,
            method,
            params
        };

    const startedAt =
        performance.now();

    const promise =
        new Promise((resolve, reject) => {
            pendingRequests.set(
                id,
                {
                    resolve,
                    reject,
                    method,
                    params,
                    startedAt
                }
            );
        });

    emitRuntimeEvent(
        "request",
        {
            id,
            method,
            params,
            request,
            startedAt
        }
    );

    transport.postMessage(request);

    return promise;
}

window.fx =
    window.fx || {};

fx.transport = transport;
fx.invoke = invoke;

fx.ping = function ()
{
    return invoke(
        "fx.ping"
    );
};

fx.version = function ()
{
    return invoke(
        "fx.version"
    );
};

fx.closeApplication = function ()
{
    return invoke(
        "fx.closeApplication"
    );
};

fx.close = fx.closeApplication;

fx.recalculateInputRegions = function ()
{
    normalizeInputRegionSugar();

    return invoke(
        "fx.recalculateInputRegions"
    );
};

fx.pushString = function (
    data
)
{
    let text;

    if (typeof data === "string")
    {
        text = data;
    }
    else
    {
        try
        {
            text =
                JSON.stringify(data);
        }
        catch
        {
            text =
                String(data);
        }
    }

    if (text === undefined)
    {
        text =
            String(data);
    }

    return invoke(
        "fx.pushString",
        {
            data: text
        }
    );
};

fx.requestFileContent = function (
    path
)
{
    return invoke(
        "fx.requestFileContent",
        { path }
    );
};

fx.writeFile = function (
    path,
    data,
    binary = false
)
{
    return invoke(
        "fx.writeFile",
        {
            path,
            data,
            binary
        }
    );
};

fx.removeFile = function (
    path
)
{
    return invoke(
        "fx.removeFile",
        { path }
    );
};

fx.scanDirectory = function (
    path
)
{
    return invoke(
        "fx.scanDirectory",
        { path }
    );
};

fx.saveToCache = function (
    data,
    key
)
{
    return invoke(
        "fx.saveToCache",
        {
            key,
            value: data
        }
    );
};

fx.getValueFromCache = function (
    key
)
{
    return invoke(
        "fx.getValueFromCache",
        { key }
    );
};

fx.getKeyValues = function ()
{
    return invoke(
        "fx.getKeyValues"
    );
};

fx.deleteFromCache = function (
    key
)
{
    return invoke(
        "fx.deleteFromCache",
        { key }
    );
};

fx.execute = function (
    command,
    options = {}
)
{
    return invoke(
        "fx.execute",
        {
            command,
            timeout: options.timeout,
            daemon: options.daemon === true
        }
    );
};

fx.getDaemons = function ()
{
    return invoke(
        "fx.getDaemons"
    );
};

fx.killDaemon = function (
    pid
)
{
    return invoke(
        "fx.killDaemon",
        { pid }
    );
};

fx.openExternal = function (
    target
)
{
    return invoke(
        "fx.openExternal",
        { target }
    );
};

fx.registerHotkey = function (
    shortcut,
    event
)
{
    return invoke(
        "fx.registerHotkey",
        {
            shortcut,
            event
        }
    );
};

fx.localBusAddress = function ()
{
    return invoke(
        "fx.localBusAddress"
    );
};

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

window.invoke = invoke;

window.CLOSE = function ()
{
    return fx.closeApplication();
};

window.SIRs = function ()
{
    return fx.recalculateInputRegions();
};

window.push = function (
    data
)
{
    return fx.pushString(data);
};

window.read = function (
    path
)
{
    return fx.requestFileContent(path);
};

window.write = function (
    path,
    data,
    binary = false
)
{
    return fx.writeFile(path, data, binary);
};

window.remove = function (
    path
)
{
    return fx.removeFile(path);
};

window.scan = function (
    path
)
{
    return fx.scanDirectory(path);
};

window.store = function (
    data,
    key
)
{
    return fx.saveToCache(data, key);
};

window.grab = function (
    key
)
{
    return fx.getValueFromCache(key);
};

window.rob = function ()
{
    return fx.getKeyValues();
};

window.toss = function (
    key
)
{
    return fx.deleteFromCache(key);
};

window.exec = function (
    command,
    options = {}
)
{
    return fx.execute(command, options);
};

window.getDaemons = function ()
{
    return fx.getDaemons();
};

window.kill = function (
    pid
)
{
    return fx.killDaemon(pid);
};

window.hotkey = function (
    shortcut,
    event
)
{
    return fx.registerHotkey(shortcut, event);
};

window.openExternal = function (
    target
)
{
    return fx.openExternal(target);
};
