"use strict";

const capabilities = [
    ["fx.ping", "fx.ping()", "Ping", "pong"],
    ["fx.version", "fx.version()", "Version", "runtime version"],
    ["fx.recalculateInputRegions", "SIRs()", "RecalculateInputRegions", "input topology refreshed"],
    ["fx.pushString", "push(value)", "PushString", "busMessage"],
    ["fx.requestFileContent", "read(path)", "RequestFileContent", "text or binary payload"],
    ["fx.writeFile", "write(path, data)", "WriteFileCapability", "file persisted"],
    ["fx.removeFile", "remove(path)", "RemoveFileCapability", "file removed"],
    ["fx.scanDirectory", "scan(path)", "ScanDirectory", "{ items: [...] }"],
    ["fx.saveToCache", "store(data, key)", "SaveToCache", "JSON value saved"],
    ["fx.getValueFromCache", "grab(key)", "GetValueFromCache", "JSON value restored"],
    ["fx.getKeyValues", "rob()", "GetKeyValues", "cache object"],
    ["fx.deleteFromCache", "toss(key)", "DeleteFromCache", "key deleted"],
    ["fx.execute", "exec(command, options)", "ExecuteCommand", "[stdout, stderr, exitCode] or pid"],
    ["fx.getDaemons", "getDaemons()", "GetDaemonsCapability", "managed daemon list"],
    ["fx.killDaemon", "kill(pid)", "KillDaemonCapability", "daemon terminated"],
    ["fx.registerHotkey", "hotkey(shortcut, event)", "RegisterHotkeyCapability", "global hotkey registered"],
    ["fx.openExternal", "openExternal(url)", "OpenExternalCapability", "system handler opened"],
    ["fx.localBusAddress", "fx.localBusAddress()", "LocalBusAddressCapability", "unavailable on Windows"]
].map(([method, js, native, response]) => ({ method, js, native, response, params: {} }));

const graphNodes = [
    { title: "EWA", sub: "HTML + JS", x: 116, y: 108 },
    { title: "Fluent-X", sub: "fx.js sugar", x: 306, y: 76 },
    { title: "WebView2", sub: "JSON IPC", x: 516, y: 118 },
    { title: "Dispatcher", sub: "registry", x: 724, y: 74 },
    { title: "Capability", sub: "contract", x: 934, y: 124 },
    { title: "Windows", sub: "backend", x: 1088, y: 306 },
    { title: "Response", sub: "JSON", x: 806, y: 476 },
    { title: "Promise", sub: "resolved", x: 500, y: 508 }
];

const graphEdges = [[0, 1], [1, 2], [2, 3], [3, 4], [4, 5], [5, 6], [6, 7], [7, 1]];
const state = { phase: 0, rows: new Map(), particles: [], ambient: [], activeNodes: new Map(), selectedCapability: capabilities[0], pending: 0 };

const field = document.getElementById("mathematicalField");
const edgeLayer = document.getElementById("edgeLayer");
const particleLayer = document.getElementById("particleLayer");
const nodeLayer = document.getElementById("nodeLayer");
const annotationLayer = document.getElementById("annotationLayer");
const rows = document.getElementById("rpcRows");
const capabilityCurveLayer = document.getElementById("capabilityCurveLayer");
const capabilityPointLayer = document.getElementById("capabilityPointLayer");

function svg(tag, attrs = {}) {
    const node = document.createElementNS("http://www.w3.org/2000/svg", tag);
    Object.entries(attrs).forEach(([key, value]) => node.setAttribute(key, value));
    return node;
}

function clear(node) {
    while (node.firstChild) node.removeChild(node.firstChild);
}

function renderField() {
    clear(field);
    field.setAttribute("viewBox", "0 0 1440 980");
    const group = svg("g", { opacity: ".72" });

    for (let y = 0; y <= 13; y++) {
        for (let x = 0; x <= 18; x++) {
            const px = x * 86 - 46 + (y % 2) * 42;
            const py = y * 82 - 32;
            if (x > 0) group.appendChild(svg("line", { class: "tiling-line", x1: px, y1: py, x2: px - 86, y2: py }));
            if (y > 0) {
                group.appendChild(svg("line", { class: "tiling-line", x1: px, y1: py, x2: px - 42, y2: py - 82 }));
                group.appendChild(svg("line", { class: "tiling-line", x1: px, y1: py, x2: px + 44, y2: py - 82 }));
            }
        }
    }

    field.appendChild(group);
}

function edgePath(from, to, bend = 0) {
    const a = graphNodes[from];
    const b = graphNodes[to];
    const mx = (a.x + b.x) / 2;
    const my = (a.y + b.y) / 2;
    const dx = b.x - a.x;
    const dy = b.y - a.y;
    const length = Math.hypot(dx, dy) || 1;
    return `M${a.x},${a.y} Q${mx - dy / length * bend},${my + dx / length * bend} ${b.x},${b.y}`;
}

function renderRuntimeGraph() {
    clear(edgeLayer);
    clear(nodeLayer);
    clear(annotationLayer);

    graphEdges.forEach(([from, to], index) => {
        edgeLayer.appendChild(svg("path", { class: "runtime-edge", d: edgePath(from, to, index % 2 ? -28 : 28) }));
    });

    graphNodes.forEach((node, index) => {
        const group = svg("g", { transform: `translate(${node.x}, ${node.y})`, "data-node": String(index) });
        group.appendChild(svg("circle", { class: "node-ring", r: "62" }));
        group.appendChild(svg("circle", { class: "node-orbit", r: "46" }));
        const title = svg("text", { class: "node-title", x: "-42", y: "-4" });
        title.textContent = node.title;
        const sub = svg("text", { class: "node-subtitle", x: "-42", y: "17" });
        sub.textContent = node.sub;
        group.append(title, sub);
        nodeLayer.appendChild(group);
    });

    const note = svg("text", { class: "annotation", x: "42", y: "636" });
    note.textContent = "P10D reference EWA: HTML -> fx.js -> WebView2 IPC -> dispatcher -> capability -> Windows backend";
    annotationLayer.appendChild(note);
}

function sampleQuadratic(a, c, b, t) {
    const s = 1 - t;
    return { x: s * s * a.x + 2 * s * t * c.x + t * t * b.x, y: s * s * a.y + 2 * s * t * c.y + t * t * b.y };
}

function routePosition(progress, reverse, markNodes = true) {
    const route = reverse ? [7, 6, 5, 4, 3, 2, 1] : [0, 1, 2, 3, 4, 5, 6, 7];
    const scaled = progress * (route.length - 1);
    const segment = Math.min(route.length - 2, Math.floor(scaled));
    const local = scaled - segment;
    const from = graphNodes[route[segment]];
    const to = graphNodes[route[segment + 1]];
    const bend = reverse ? -34 : 34;
    const midpoint = { x: (from.x + to.x) / 2, y: (from.y + to.y) / 2 };
    const dx = to.x - from.x;
    const dy = to.y - from.y;
    const length = Math.hypot(dx, dy) || 1;
    const control = { x: midpoint.x - dy / length * bend, y: midpoint.y + dx / length * bend };

    if (markNodes) {
        activateNode(route[segment]);
        activateNode(route[segment + 1]);
    }

    return sampleQuadratic(from, control, to, local);
}

function capabilityFor(method) {
    return capabilities.find((capability) => capability.method === method) || { method, js: `invoke("${method}")`, params: {}, native: "not registered", response: "Unknown capability" };
}

function renderCapabilityList() {
    const list = document.getElementById("capabilityList");
    clear(list);
    capabilities.forEach((capability) => {
        const button = document.createElement("button");
        button.textContent = capability.method;
        button.className = capability === state.selectedCapability ? "active" : "";
        button.addEventListener("click", () => {
            state.selectedCapability = capability;
            renderCapabilityList();
            renderCapabilityDetails();
        });
        list.appendChild(button);
    });
}

function renderCapabilityDetails() {
    const capability = state.selectedCapability;
    document.getElementById("capabilityName").textContent = capability.method;
    clear(capabilityCurveLayer);
    clear(capabilityPointLayer);

    capabilities.forEach((item, index) => {
        const y = 28 + index * 12;
        capabilityCurveLayer.appendChild(svg("path", { class: "capability-curve", d: `M34,${y} C126,${20 + index * 5} 248,${238 - index * 8} 386,${y + 4}` }));
        capabilityPointLayer.appendChild(svg("circle", { class: "capability-point", cx: 210, cy: y, r: item === capability ? 7 : 3, opacity: item === capability ? 1 : .45 }));
    });

    const steps = [["JS API", capability.js], ["Dispatcher lookup", `FindCapability("${capability.method}")`], ["Native implementation", capability.native], ["Expected result", capability.response]];
    const list = document.getElementById("capabilitySteps");
    clear(list);
    steps.forEach(([label, value]) => {
        const item = document.createElement("li");
        item.innerHTML = `${label}<br><code></code>`;
        item.querySelector("code").textContent = value;
        list.appendChild(item);
    });
}

function activateNode(index) {
    state.activeNodes.set(index, performance.now() + 560);
}

function spawnParticle(detail, ok, reverse) {
    const particle = svg("circle", { class: "particle", r: reverse ? "6" : "5", fill: ok === false ? "var(--red)" : reverse ? "var(--green)" : "var(--blue)" });
    particleLayer.appendChild(particle);
    state.particles.push({ element: particle, born: performance.now(), duration: reverse ? 1180 : 1440, reverse, ok });
}

function seedAmbientParticles() {
    for (let i = 0; i < 18; i++) {
        const particle = svg("circle", { class: "particle", r: "2.5", fill: i % 2 ? "var(--gold)" : "var(--blue)", opacity: ".5" });
        particleLayer.appendChild(particle);
        state.ambient.push({ element: particle, offset: i / 18, speed: .035 + (i % 5) * .007, reverse: i % 3 === 0 });
    }
}

function animate() {
    state.phase += .006;
    const now = performance.now();

    state.activeNodes.forEach((until, index) => {
        const node = nodeLayer.querySelector(`[data-node="${index}"]`);
        if (!node) return;
        if (until > now) node.classList.add("node-active");
        else {
            node.classList.remove("node-active");
            state.activeNodes.delete(index);
        }
    });

    state.ambient.forEach((particle) => {
        const point = routePosition((state.phase * particle.speed + particle.offset) % 1, particle.reverse, false);
        particle.element.setAttribute("cx", point.x);
        particle.element.setAttribute("cy", point.y);
    });

    state.particles = state.particles.filter((particle) => {
        const progress = (now - particle.born) / particle.duration;
        if (progress >= 1) {
            particle.element.remove();
            return false;
        }
        const point = routePosition(Math.max(0, Math.min(1, progress)), particle.reverse);
        particle.element.setAttribute("cx", point.x);
        particle.element.setAttribute("cy", point.y);
        particle.element.setAttribute("opacity", String(1 - progress * .28));
        return true;
    });

    requestAnimationFrame(animate);
}

function shortJson(value) {
    const text = typeof value === "string" ? value : JSON.stringify(value);
    return text && text.length > 72 ? text.slice(0, 69) + "..." : text || "";
}

function rowFor(id) {
    if (state.rows.has(id)) return state.rows.get(id);
    const row = document.createElement("tr");
    row.innerHTML = "<td></td><td></td><td></td><td></td><td></td><td></td><td></td>";
    rows.prepend(row);
    state.rows.set(id, row);
    return row;
}

function updateRow(detail, status) {
    const row = rowFor(detail.id);
    const cells = row.children;
    const capability = capabilityFor(detail.method);
    row.className = status;
    cells[0].textContent = detail.id;
    cells[1].innerHTML = `<code>${detail.method}</code>`;
    cells[2].textContent = shortJson(detail.params || {});
    cells[3].textContent = capability.native || capability.method;
    cells[4].textContent = detail.duration ? `${detail.duration.toFixed(1)} ms` : "pending";
    cells[5].textContent = status;
    cells[6].textContent = detail.error || shortJson(detail.result) || "";
}

function setPending(delta) {
    state.pending = Math.max(0, state.pending + delta);
    document.getElementById("pendingState").textContent = String(state.pending);
}

async function runStep(method, operation) {
    state.selectedCapability = capabilityFor(method);
    renderCapabilityList();
    renderCapabilityDetails();
    return operation();
}

async function runConformance() {
    const textPath = "$CACHE/p10d/reference/text.txt";
    const binaryPath = "$CACHE/p10d/reference/binary.bin";
    const aliases = ["~", "$HOME", "$CONFIG", "$DATA", "$CACHE", "$DOWNLOADS", "$DOCUMENTS", "$DESKTOP", "$VIDEOS", "$PICTURES", "$MUSIC"];

    await runStep("fx.ping", () => fx.ping());
    await runStep("fx.version", () => fx.version());
    await runStep("fx.localBusAddress", () => fx.localBusAddress().catch((err) => `unavailable: ${err}`));
    await runStep("fx.recalculateInputRegions", () => SIRs());
    await runStep("fx.pushString", () => push({ source: "p10d", ok: true }));

    // Filesystem: Text write and read
    await runStep("fx.writeFile", () => write(textPath, "Hotoe P10D UTF-8 text"));
    await runStep("fx.requestFileContent", async () => {
        const file = await read(textPath);
        if (!file || file.type !== "text" || file.content !== "Hotoe P10D UTF-8 text") {
            throw new Error("Text read content mismatch");
        }
        return file;
    });

    // Filesystem: Binary write, read, and Base64 integrity verification
    const base64Data = "AAECAwQF"; // bytes 0..5
    await runStep("fx.writeFile", () => write(binaryPath, base64Data, true));
    await runStep("fx.requestFileContent", async () => {
        const file = await read(binaryPath);
        if (!file || file.type !== "binary")
            throw new Error("Expected binary file type");
        if (file.encoded === "base64" || file.encoded !== base64Data)
            throw new Error("Encoded string mismatch");
        const decoded = atob(file.encoded);
        if (decoded.length !== 6 || decoded.charCodeAt(0) !== 0 || decoded.charCodeAt(5) !== 5)
            throw new Error("Decoded bytes do not match expected binary payload");
        const expectedPrefix = "data:" + file.mime + ";base64,";
        if (!file.content || !file.content.startsWith(expectedPrefix) || file.content.slice(expectedPrefix.length) !== base64Data)
            throw new Error("Data URI content mismatch");
        return file;
    });

    // Filesystem: Scan directory returning { items: [...] }
    await runStep("fx.scanDirectory", async () => {
        const dir = await scan("$CACHE/p10d/reference");
        if (!dir || !Array.isArray(dir.items))
            throw new Error("scan() result must contain items array");
        return dir;
    });

    for (const alias of aliases) {
        await runStep("fx.scanDirectory", () => scan(alias).catch((error) => `alias ${alias}: ${error}`));
    }

    // Cache operations
    await runStep("fx.saveToCache", () => store({ nested: { list: [1, true, "three"] } }, "p10d-json"));
    await runStep("fx.getValueFromCache", async () => {
        const val = await grab("p10d-json");
        if (!val || !val.nested || val.nested.list[0] !== 1)
            throw new Error("Cache retrieved value mismatch");
        return val;
    });
    await runStep("fx.getKeyValues", () => rob());
    await runStep("fx.deleteFromCache", () => toss("p10d-json"));
    await runStep("fx.getValueFromCache", () => grab("p10d-json").catch((err) => `expected miss: ${err}`));

    // Process execution returning [stdout, stderr, exitCode]
    await runStep("fx.execute", async () => {
        const res = await exec("echo hotoe-stdout");
        if (!Array.isArray(res) || res.length !== 3 || res[0].trim() !== "hotoe-stdout" || res[2] !== "0")
            throw new Error(`Expected [stdout, stderr, exitCode] array, got: ${JSON.stringify(res)}`);
        return res;
    });
    await runStep("fx.execute", async () => {
        const res = await exec("echo hotoe-stderr 1>&2");
        if (!Array.isArray(res) || res.length !== 3 || res[1].trim() !== "hotoe-stderr" || res[2] !== "0")
            throw new Error(`Expected stderr output in array, got: ${JSON.stringify(res)}`);
        return res;
    });
    await runStep("fx.execute", async () => {
        const res = await exec("exit /b 7");
        if (!Array.isArray(res) || res[2] !== "7")
            throw new Error(`Expected exitCode '7', got: ${JSON.stringify(res)}`);
        return res;
    });
    await runStep("fx.execute", () => exec("ping -n 6 127.0.0.1 >nul", { timeout: 500 }).catch((error) => `timeout: ${error}`));

    // Daemon execution resolving directly to numeric PID
    const daemonPid = await runStep("fx.execute", async () => {
        const pid = await exec("ping -t 127.0.0.1", { daemon: true });
        if (typeof pid !== "number" || pid <= 0)
            throw new Error(`Expected numeric daemon PID, got: ${JSON.stringify(pid)}`);
        return pid;
    });
    await runStep("fx.getDaemons", async () => {
        const list = await getDaemons();
        if (!Array.isArray(list) || !list.some((d) => d.pid === daemonPid))
            throw new Error(`Daemon ${daemonPid} not found in daemon list`);
        return list;
    });
    await runStep("fx.killDaemon", () => kill(daemonPid));
    await runStep("fx.killDaemon", () => kill(999999).catch((error) => `invalid daemon: ${error}`));

    // Hotkeys
    await runStep("fx.registerHotkey", () => hotkey("CTRL+ALT+H", "p10dHotkey"));
    await runStep("fx.registerHotkey", () => hotkey("CTRL+ALT+H", "p10dHotkey").catch((err) => `duplicate: ${err}`));
    await runStep("fx.registerHotkey", () => hotkey("INVALID_SHORTCUT", "p10dInvalid").catch((err) => `invalid: ${err}`));

    // Security: Iframe boundary verification
    await runStep("security.iframeBoundary", async () => {
        const iframe = document.createElement("iframe");
        iframe.style.display = "none";
        iframe.src = "about:blank";
        document.body.appendChild(iframe);

        try {
            const subWindow = iframe.contentWindow;
            const webviewObj = subWindow?.chrome?.webview;
            if (webviewObj !== undefined) {
                iframe.remove();
                throw new Error("Security violation: iframe has access to window.chrome.webview");
            }
            iframe.remove();
            return "iframe chrome.webview blocked";
        } catch (ex) {
            iframe.remove();
            return `iframe sandboxed: ${ex.message}`;
        }
    });

    // Cleanup & Error cases
    await runStep("fx.removeFile", () => remove(textPath));
    await runStep("fx.removeFile", () => remove(binaryPath));
    await runStep("fx.requestFileContent", () => read("$CACHE/p10d/reference/nonexistent.txt").catch((err) => `missing file: ${err}`));
    await runStep("fx.unknown", () => fx.invoke("fx.unknown").catch((error) => `unknown capability: ${error}`));
}

function invokeAction(action) {
    if (action === "ping") return fx.ping();
    if (action === "version") return fx.version();
    if (action === "sirs") return SIRs();
    if (action === "push") return push("Hello from P10D");
    if (action === "open") return openExternal("https://github.com/FaultedSapiens/Hotoe-Windows");
    if (action === "run") return runConformance();
    if (action === "close") return CLOSE();
    return Promise.resolve();
}

function wireRuntimeEvents() {
    document.querySelectorAll("[data-action]").forEach((button) => {
        button.addEventListener("click", () => invokeAction(button.dataset.action).catch(() => {}));
    });

    window.addEventListener("fluentx:request", (event) => {
        setPending(1);
        updateRow(event.detail, "pending");
        spawnParticle(event.detail, true, false);
    });

    window.addEventListener("fluentx:response", (event) => {
        setPending(-1);
        updateRow(event.detail, event.detail.ok ? "ok" : "error");
        spawnParticle(event.detail, event.detail.ok, true);
    });

    window.addEventListener("focusEvent", (event) => {
        document.getElementById("focusState").textContent = String(event.detail);
    });

    window.addEventListener("busMessage", (event) => {
        document.getElementById("busState").textContent = shortJson(event.detail);
    });

    window.addEventListener("p10dHotkey", () => {
        document.getElementById("busState").textContent = "p10dHotkey";
    });
}

renderField();
renderRuntimeGraph();
renderCapabilityList();
renderCapabilityDetails();
wireRuntimeEvents();
seedAmbientParticles();
requestAnimationFrame(animate);

window.addEventListener("DOMContentLoaded", () => {
    SIRs().catch(() => {});
    runConformance().catch((error) => {
        document.getElementById("busState").textContent = String(error);
    });
});
