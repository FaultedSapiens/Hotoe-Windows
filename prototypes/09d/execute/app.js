"use strict";

const capabilities = [
    {
        method: "fx.ping",
        js: "fx.ping()",
        params: {},
        native: "Ping",
        response: "pong"
    },
    {
        method: "fx.version",
        js: "fx.version()",
        params: {},
        native: "Version",
        response: "0.1"
    },
    {
        method: "fx.closeApplication",
        js: "CLOSE()",
        params: {},
        native: "Close",
        response: "shutdown requested"
    },
    {
        method: "fx.recalculateInputRegions",
        js: "SIRs()",
        params: {},
        native: "RecalculateInputRegions",
        response: "input topology refreshed"
    },
    {
        method: "fx.pushString",
        js: "push(\"Hello\")",
        params: { data: "Hello" },
        native: "PushString",
        response: "busMessage"
    }
];

const graphNodes = [
    { title: "Application", sub: "HTML intent", x: 116, y: 108 },
    { title: "Fluent-X JS", sub: "fx.js", x: 306, y: 76 },
    { title: "JSON RPC", sub: "id + method", x: 516, y: 118 },
    { title: "Dispatcher", sub: "FindCapability", x: 724, y: 74 },
    { title: "Capability", sub: "native function", x: 934, y: 124 },
    { title: "Backend", sub: "RuntimeHost", x: 1088, y: 306 },
    { title: "Response", sub: "RuntimeResponse", x: 806, y: 476 },
    { title: "Promise", sub: "settlement", x: 500, y: 508 }
];

const graphEdges = [
    [0, 1],
    [1, 2],
    [2, 3],
    [3, 4],
    [4, 5],
    [5, 6],
    [6, 7],
    [7, 1]
];

const state = {
    phase: 0,
    rows: new Map(),
    particles: [],
    ambient: [],
    activeNodes: new Map(),
    selectedCapability: capabilities[0],
    pending: 0
};

const field = document.getElementById("mathematicalField");
const runtimeGraph = document.getElementById("runtimeGraph");
const tessellationLayer = document.getElementById("tessellationLayer");
const braidLayer = document.getElementById("braidLayer");
const edgeLayer = document.getElementById("edgeLayer");
const particleLayer = document.getElementById("particleLayer");
const nodeLayer = document.getElementById("nodeLayer");
const annotationLayer = document.getElementById("annotationLayer");
const rows = document.getElementById("rpcRows");
const capabilityCurveLayer = document.getElementById("capabilityCurveLayer");
const capabilityPointLayer = document.getElementById("capabilityPointLayer");

function svg(tag, attrs = {}) {
    const node =
        document.createElementNS(
            "http://www.w3.org/2000/svg",
            tag
        );

    Object.entries(attrs).forEach(([key, value]) => {
        node.setAttribute(key, value);
    });

    return node;
}

function clear(node) {
    while (node.firstChild) {
        node.removeChild(node.firstChild);
    }
}

function nodePoint(index) {
    return graphNodes[index];
}

function edgePath(from, to, bend = 0) {
    const a = nodePoint(from);
    const b = nodePoint(to);
    const mx = (a.x + b.x) / 2;
    const my = (a.y + b.y) / 2;
    const dx = b.x - a.x;
    const dy = b.y - a.y;
    const length = Math.hypot(dx, dy) || 1;
    const nx = -dy / length;
    const ny = dx / length;
    const cx = mx + nx * bend;
    const cy = my + ny * bend;

    return `M${a.x},${a.y} Q${cx},${cy} ${b.x},${b.y}`;
}

function sampleQuadratic(a, c, b, t) {
    const s = 1 - t;

    return {
        x: s * s * a.x + 2 * s * t * c.x + t * t * b.x,
        y: s * s * a.y + 2 * s * t * c.y + t * t * b.y
    };
}

function routePosition(progress, reverse, markNodes = true) {
    const route =
        reverse
            ? [7, 6, 5, 4, 3, 2, 1]
            : [0, 1, 2, 3, 4, 5, 6, 7];

    const scaled =
        progress * (route.length - 1);

    const segment =
        Math.min(
            route.length - 2,
            Math.floor(scaled)
        );

    const local =
        scaled - segment;

    const from =
        nodePoint(route[segment]);

    const to =
        nodePoint(route[segment + 1]);

    const bend =
        reverse ? -34 : 34;

    const midpoint = {
        x: (from.x + to.x) / 2,
        y: (from.y + to.y) / 2
    };

    const dx = to.x - from.x;
    const dy = to.y - from.y;
    const length = Math.hypot(dx, dy) || 1;

    const control = {
        x: midpoint.x - dy / length * bend,
        y: midpoint.y + dx / length * bend
    };

    if (markNodes) {
        activateNode(route[segment]);
        activateNode(route[segment + 1]);
    }

    return sampleQuadratic(
        from,
        control,
        to,
        local
    );
}

function renderField() {
    clear(field);
    field.setAttribute("viewBox", "0 0 1440 980");

    const group =
        svg("g", {
            opacity: ".72"
        });

    const cols = 18;
    const rowsCount = 13;
    const points = [];

    for (let y = 0; y <= rowsCount; y++) {
        for (let x = 0; x <= cols; x++) {
            const px = x * 86 - 46 + (y % 2) * 42;
            const py = y * 82 - 32;
            points.push({ x: px, y: py });

            if (x > 0) {
                group.appendChild(svg("line", {
                    class: "tiling-line",
                    x1: px,
                    y1: py,
                    x2: px - 86,
                    y2: py
                }));
            }

            if (y > 0) {
                group.appendChild(svg("line", {
                    class: "tiling-line",
                    x1: px,
                    y1: py,
                    x2: px - 42,
                    y2: py - 82
                }));

                group.appendChild(svg("line", {
                    class: "tiling-line",
                    x1: px,
                    y1: py,
                    x2: px + 44,
                    y2: py - 82
                }));
            }
        }
    }

    points
        .filter((_, index) => index % 7 === 0)
        .forEach((point, index) => {
            group.appendChild(svg("circle", {
                class: "tiling-circle",
                cx: point.x,
                cy: point.y,
                r: 18 + (index % 5) * 9
            }));
        });

    field.appendChild(group);
}

function renderTessellation() {
    clear(tessellationLayer);

    for (let i = 0; i < 34; i++) {
        const angle = i * Math.PI * (3 - Math.sqrt(5));
        const radius = 24 + i * 16;
        const x = 640 + Math.cos(angle) * radius;
        const y = 318 + Math.sin(angle) * radius * .74;

        tessellationLayer.appendChild(svg("circle", {
            class: "tiling-circle",
            cx: x.toFixed(2),
            cy: y.toFixed(2),
            r: (10 + (i % 6) * 6).toFixed(2)
        }));

        if (i > 2) {
            const previousAngle = (i - 3) * Math.PI * (3 - Math.sqrt(5));
            const previousRadius = 24 + (i - 3) * 16;

            tessellationLayer.appendChild(svg("line", {
                class: "tiling-line",
                x1: x.toFixed(2),
                y1: y.toFixed(2),
                x2: (640 + Math.cos(previousAngle) * previousRadius).toFixed(2),
                y2: (318 + Math.sin(previousAngle) * previousRadius * .74).toFixed(2)
            }));
        }
    }
}

function renderRuntimeGraph() {
    clear(edgeLayer);
    clear(nodeLayer);
    clear(annotationLayer);
    clear(braidLayer);
    renderTessellation();

    graphEdges.forEach(([from, to], index) => {
        edgeLayer.appendChild(svg("path", {
            class: "runtime-edge",
            d: edgePath(from, to, index % 2 ? -28 : 28)
        }));
    });

    for (let i = 0; i < 9; i++) {
        braidLayer.appendChild(svg("path", {
            class: "braid",
            stroke: i % 2 ? "var(--blue)" : "var(--violet)",
            d: braidedPath(i)
        }));
    }

    graphNodes.forEach((node, index) => {
        const group =
            svg("g", {
                transform: `translate(${node.x}, ${node.y})`,
                "data-node": String(index)
            });

        group.appendChild(svg("circle", {
            class: "node-ring",
            r: "62"
        }));

        group.appendChild(svg("circle", {
            class: "node-orbit",
            r: "46"
        }));

        const title =
            svg("text", {
                class: "node-title",
                x: "-42",
                y: "-4"
            });

        title.textContent = node.title;

        const sub =
            svg("text", {
                class: "node-subtitle",
                x: "-42",
                y: "17"
            });

        sub.textContent = node.sub;

        group.append(title, sub);
        nodeLayer.appendChild(group);
    });

    const note =
        svg("text", {
            class: "annotation",
            x: "42",
            y: "636"
        });

    note.textContent =
        "blue particles are requests; green particles are resolved responses; red particles are rejected responses";

    annotationLayer.appendChild(note);
}

function braidedPath(index) {
    const y = 238 + index * 19;
    const amp = 22 + (index % 3) * 7;
    const phase = index * .7;
    let d = `M84,${y}`;

    for (let x = 136; x <= 1180; x += 58) {
        const controlY =
            y + Math.sin(x * .025 + phase) * amp;
        const endY =
            y + Math.cos(x * .019 + phase) * amp * .45;
        d += ` Q${x - 29},${controlY.toFixed(2)} ${x},${endY.toFixed(2)}`;
    }

    return d;
}

function capabilityFor(method) {
    return capabilities.find(
        (capability) => capability.method === method
    ) || {
        method,
        js: `invoke("${method}")`,
        params: {},
        native: "not registered",
        response: "Unknown capability"
    };
}

function renderCapabilityList() {
    const list =
        document.getElementById("capabilityList");

    clear(list);

    capabilities.forEach((capability) => {
        const button =
            document.createElement("button");

        button.textContent =
            capability.method;

        button.className =
            capability === state.selectedCapability
                ? "active"
                : "";

        button.addEventListener("click", () => {
            state.selectedCapability = capability;
            renderCapabilityList();
            renderCapabilityDetails();
        });

        list.appendChild(button);
    });
}

function renderCapabilityDetails() {
    const capability =
        state.selectedCapability;

    document.getElementById("capabilityName").textContent =
        capability.method;

    renderCapabilityDiagram(capability);

    const payload = {
        id: "n",
        method: capability.method,
        params: capability.params
    };

    const steps = [
        ["JS API", capability.js],
        ["RPC payload", JSON.stringify(payload)],
        ["Dispatcher lookup", `FindCapability("${capability.method}")`],
        ["Native implementation", capability.native],
        ["Response", capability.response]
    ];

    const list =
        document.getElementById("capabilitySteps");

    clear(list);

    steps.forEach(([label, value]) => {
        const item =
            document.createElement("li");

        item.innerHTML =
            `${label}<br><code></code>`;

        item.querySelector("code").textContent =
            value;

        list.appendChild(item);
    });
}

function renderCapabilityDiagram(capability) {
    clear(capabilityCurveLayer);
    clear(capabilityPointLayer);

    const selected =
        capabilities.indexOf(capability);

    for (let i = 0; i < capabilities.length; i++) {
        const y =
            44 + i * 42;

        capabilityCurveLayer.appendChild(svg("path", {
            class: "capability-curve",
            d: `M34,${y} C126,${20 + i * 9} 248,${238 - i * 18} 386,${y + 4}`
        }));

        capabilityPointLayer.appendChild(svg("circle", {
            class: "capability-point",
            cx: 210,
            cy: y + Math.sin(i) * 10,
            r: i === selected ? 7 : 3,
            opacity: i === selected ? 1 : .45
        }));
    }
}

function activateNode(index) {
    state.activeNodes.set(
        index,
        performance.now() + 560
    );
}

function spawnParticle(detail, ok, reverse) {
    const particle =
        svg("circle", {
            class: "particle",
            r: reverse ? "6" : "5",
            fill: ok === false
                ? "var(--red)"
                : reverse
                    ? "var(--green)"
                    : "var(--blue)"
        });

    particleLayer.appendChild(particle);

    state.particles.push({
        element: particle,
        born: performance.now(),
        duration: reverse ? 1180 : 1440,
        reverse,
        ok
    });
}

function seedAmbientParticles() {
    for (let i = 0; i < 18; i++) {
        const particle =
            svg("circle", {
                class: "particle",
                r: "2.5",
                fill: i % 2 ? "var(--gold)" : "var(--blue)",
                opacity: ".5"
            });

        particleLayer.appendChild(particle);

        state.ambient.push({
            element: particle,
            offset: i / 18,
            speed: .035 + (i % 5) * .007,
            reverse: i % 3 === 0
        });
    }
}

function animate() {
    state.phase += .006;

    const now =
        performance.now();

    braidLayer
        .querySelectorAll(".braid")
        .forEach((path, index) => {
            path.setAttribute(
                "d",
                braidedPath(index + state.phase * 3)
            );
        });

    state.activeNodes.forEach((until, index) => {
        const node =
            nodeLayer.querySelector(`[data-node="${index}"]`);

        if (!node) {
            return;
        }

        if (until > now) {
            node.classList.add("node-active");
        } else {
            node.classList.remove("node-active");
            state.activeNodes.delete(index);
        }
    });

    state.ambient.forEach((particle) => {
        const point =
            routePosition(
                (state.phase * particle.speed + particle.offset) % 1,
                particle.reverse,
                false
            );

        particle.element.setAttribute("cx", point.x);
        particle.element.setAttribute("cy", point.y);
    });

    state.particles =
        state.particles.filter((particle) => {
            const progress =
                (now - particle.born) / particle.duration;

            if (progress >= 1) {
                particle.element.remove();
                return false;
            }

            const point =
                routePosition(
                    Math.max(0, Math.min(1, progress)),
                    particle.reverse
                );

            particle.element.setAttribute("cx", point.x);
            particle.element.setAttribute("cy", point.y);
            particle.element.setAttribute(
                "opacity",
                String(1 - progress * .28)
            );

            return true;
        });

    requestAnimationFrame(animate);
}

function shortJson(value) {
    const text =
        JSON.stringify(value);

    if (!text) {
        return "";
    }

    return text.length > 48
        ? text.slice(0, 45) + "..."
        : text;
}

function rowFor(id) {
    if (state.rows.has(id)) {
        return state.rows.get(id);
    }

    const row =
        document.createElement("tr");

    row.innerHTML =
        "<td></td><td></td><td></td><td></td><td></td><td></td><td></td>";

    rows.prepend(row);
    state.rows.set(id, row);

    return row;
}

function updateRow(detail, status) {
    const row =
        rowFor(detail.id);

    const cells =
        row.children;

    const capability =
        capabilityFor(detail.method);

    row.className =
        status;

    cells[0].textContent =
        detail.id;

    cells[1].innerHTML =
        `<code>${detail.method}</code>`;

    cells[2].textContent =
        shortJson(detail.params || {});

    cells[3].textContent =
        capability.method;

    cells[4].textContent =
        detail.duration
            ? `${detail.duration.toFixed(1)} ms`
            : "pending";

    cells[5].textContent =
        status;

    cells[6].textContent =
        detail.error ||
        detail.result ||
        "";
}

function setPending(delta) {
    state.pending =
        Math.max(
            0,
            state.pending + delta
        );

    document.getElementById("pendingState").textContent =
        String(state.pending);
}

function invokeAction(action) {
    if (action === "ping") return fx.ping();
    if (action === "version") return fx.version();
    if (action === "sirs") return SIRs();
    if (action === "push") return push("Hello");
    if (action === "close") return CLOSE();
    return Promise.resolve();
}

function wireRuntimeEvents() {
    document
        .querySelectorAll("[data-action]")
        .forEach((button) => {
            button.addEventListener("click", () => {
                invokeAction(button.dataset.action)
                    .catch(() => {});
            });
        });

    window.addEventListener("fluentx:request", (event) => {
        setPending(1);
        updateRow(event.detail, "pending");
        spawnParticle(event.detail, true, false);

        state.selectedCapability =
            capabilityFor(event.detail.method);

        renderCapabilityList();
        renderCapabilityDetails();
    });

    window.addEventListener("fluentx:response", (event) => {
        setPending(-1);
        updateRow(
            event.detail,
            event.detail.ok ? "ok" : "error"
        );
        spawnParticle(event.detail, event.detail.ok, true);
    });

    window.addEventListener("focusEvent", (event) => {
        document.getElementById("focusState").textContent =
            String(event.detail);
    });

    window.addEventListener("busMessage", (event) => {
        document.getElementById("busState").textContent =
            event.detail;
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
});
