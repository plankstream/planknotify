// SPDX-FileCopyrightText: 2026 PlankNotify contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// The Cockpit page: PlankNotify's choices, in ~/.config/planknotifyrc of the user signed in to Cockpit.
// PlankNotify watches that file, so a change here shows on the TV at once. The test notification goes
// through the user's session, the way any program's would.

"use strict";

const $ = selector => document.querySelector(selector);

let user = null;
let settingsFile = null;
let settings = null;    // { section: { key: value } }, as the file has them
let userEnviron = [];

// Light or dark, as Cockpit's own setting says
function applyTheme() {
    const style = localStorage.getItem("shell:style") || "auto";
    const dark = style === "dark" ||
        (style === "auto" && window.matchMedia("(prefers-color-scheme: dark)").matches);
    document.documentElement.classList.toggle("dark", dark);
}
applyTheme();
window.addEventListener("storage", event => { if (event.key === "shell:style") applyTheme(); });
window.matchMedia("(prefers-color-scheme: dark)").addEventListener("change", applyTheme);

// --- The settings file ---------------------------------------------------------------------------

// The INI file Qt writes: [Section] then Key=value lines
function parseIni(text) {
    const sections = {};
    let current = null;
    for (const raw of (text || "").split("\n")) {
        const line = raw.trim();
        if (line.length === 0 || line.startsWith(";") || line.startsWith("#")) continue;
        const header = line.match(/^\[(.+)\]$/);
        if (header) {
            current = sections[header[1]] = sections[header[1]] || {};
        } else if (current && line.includes("=")) {
            const at = line.indexOf("=");
            current[line.slice(0, at).trim()] = line.slice(at + 1).trim();
        }
    }
    return sections;
}

function writeIni(sections) {
    return Object.entries(sections)
        .map(([name, keys]) => `[${name}]\n` + Object.entries(keys).map(([key, value]) => `${key}=${value}\n`).join(""))
        .join("\n");
}

function value(key, fallback) {
    const found = settings.Notifications?.[key];
    return found === undefined ? fallback : found;
}

function number(key, fallback, lowest, highest) {
    const found = parseInt(value(key, fallback), 10);
    return Number.isNaN(found) ? fallback : Math.min(highest, Math.max(lowest, found));
}

// Saves one choice, keeping everything else in the file as it is
async function save(key, newValue) {
    try {
        settings = parseIni(await settingsFile.read());
        settings.Notifications = Object.assign({}, settings.Notifications, { [key]: String(newValue) });
        await settingsFile.replace(writeIni(settings));
        showAlert("Saved. It applies on the TV at once.", "success");
        setTimeout(() => { if ($("#alert").classList.contains("success")) $("#alert").hidden = true; }, 2500);
    } catch (ex) {
        showAlert(`Couldn't save: ${ex.message || ex}`);
    }
}

// --- The user's session --------------------------------------------------------------------------

async function inSession(args) {
    return cockpit.spawn(args, { err: "message", environ: userEnviron });
}

// Which program shows notifications for the user now: its name, or "" when none does
async function owner() {
    try {
        const out = await inSession(["busctl", "--user", "--no-pager", "status", "org.freedesktop.Notifications"]);
        const comm = out.split("\n").find(line => line.startsWith("Comm="));
        return comm ? comm.slice(5).trim() : "another program";
    } catch {
        return "";
    }
}

async function sendTest() {
    try {
        await inSession(["busctl", "--user", "call", "org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                         "org.freedesktop.Notifications", "Notify", "susssasa{sv}i", "--",
                         "PlankNotify", "0", "io.github.plankstream.PlankNotify", "This is a notification",
                         "Sent from Cockpit. Programs' notifications show here, over whatever is playing.", "0", "0", "-1"]);
        showAlert("Sent. It shows on the TV now.", "success");
    } catch (ex) {
        showAlert(`Couldn't send it: ${ex.message || ex}`);
    }
}

// --- Showing -------------------------------------------------------------------------------------

function element(tag, attributes = {}, ...children) {
    const node = document.createElement(tag);
    for (const [key, attribute] of Object.entries(attributes)) {
        if (key === "class") node.className = attribute;
        else if (key.startsWith("on")) node.addEventListener(key.slice(2), attribute);
        else if (attribute === true) node.setAttribute(key, "");
        else if (attribute !== false && attribute !== null && attribute !== undefined) node.setAttribute(key, attribute);
    }
    for (const child of children.flat()) {
        if (child !== null && child !== undefined && child !== false)
            node.append(child instanceof Node ? child : document.createTextNode(String(child)));
    }
    return node;
}

function rowText(title, description) {
    return element("span", { class: "row-text" },
        element("span", { class: "row-title" }, title),
        description ? element("span", { class: "muted small" }, description) : null);
}

function switchRow({ title, description = "", checked, onChange }) {
    const input = element("input", { type: "checkbox", class: "switch" });
    input.checked = checked;
    input.addEventListener("change", () => onChange(input.checked));
    return element("label", { class: "row" }, rowText(title, description), input);
}

function selectRow({ title, description = "", options, selected, onChange }) {
    const select = element("select", { class: "filter narrow" },
        options.map(([optionValue, label]) => element("option", { value: optionValue, selected: String(optionValue) === String(selected) }, label)));
    select.addEventListener("change", () => onChange(select.value));
    return element("div", { class: "row" }, rowText(title, description), select);
}

function buttonRow({ title, description = "", label, disabled = false, onClick }) {
    return element("div", { class: "row" }, rowText(title, description),
        element("button", { class: "btn", disabled, onclick: onClick }, label));
}

function showAlert(text, kind = "danger") {
    $("#alert-text").textContent = text;
    $("#alert").className = `alert ${kind}`;
    $("#alert").hidden = false;
}

async function render() {
    const shownBy = await owner();
    const running = shownBy === "planknotify";
    $("#status").replaceChildren(
        element("div", { class: "row" }, rowText(
            running ? "Shown by PlankNotify" : shownBy ? `Shown by ${shownBy}` : "Nothing shows notifications",
            running ? "Programs' notifications show on the TV."
                : shownBy ? "Another program shows them for this user, such as Plasma's desktop; PlankNotify isn't needed there."
                : "PlankNotify starts by itself in Plasma Bigscreen. Open PlankNotify from the TV's launcher to start it now.")),
        buttonRow({ title: "Send a test notification", description: "Shows how they look on the TV, the way any program's would",
                    label: "Send", disabled: shownBy.length === 0, onClick: sendTest }));

    const secondsText = seconds => seconds === 1 ? "1 second" : `${seconds} seconds`;
    $("#settings").replaceChildren(
        switchRow({ title: "Show notifications", description: "When off, programs can still send them; they're dropped",
                    checked: value("Enabled", "true") !== "false", onChange: on => save("Enabled", on ? "true" : "false") }),
        selectRow({ title: "Corner", options: [[0, "Top left"], [1, "Top right"], [2, "Bottom left"], [3, "Bottom right"]],
                    selected: number("Corner", 1, 0, 3), onChange: corner => save("Corner", corner) }),
        selectRow({ title: "Size", options: [[0, "Small"], [1, "Medium"], [2, "Large"]],
                    selected: number("Size", 1, 0, 2), onChange: size => save("Size", size) }),
        selectRow({ title: "Stays up for", description: "As long as it needs: 6 to 20 seconds, by its length, or what the program asks for",
                    options: [[0, "As long as it needs"], [5, secondsText(5)], [10, secondsText(10)], [20, secondsText(20)]],
                    selected: number("Seconds", 0, 0, 60), onChange: seconds => save("Seconds", seconds) }));
}

async function load() {
    $("#loading").hidden = false;
    $("#content").hidden = true;
    try {
        user = await cockpit.user();
        $("#user").textContent = user.name;
        const runtime = `/run/user/${user.id}`;
        userEnviron = [`XDG_RUNTIME_DIR=${runtime}`, `DBUS_SESSION_BUS_ADDRESS=unix:path=${runtime}/bus`];
        if (settingsFile) settingsFile.close();
        settingsFile = cockpit.file(`${user.home}/.config/planknotifyrc`);
        settings = parseIni(await settingsFile.read());
        await render();
        $("#content").hidden = false;
    } catch (ex) {
        showAlert(String(ex.message || ex.problem || ex));
    } finally {
        $("#loading").hidden = true;
    }
}

$("#reload").addEventListener("click", load);
$("#alert-close").addEventListener("click", () => { $("#alert").hidden = true; });
load();
