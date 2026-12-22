.pragma library
.import "uq-page.js" as UqPage
// Pure helpers for uQbit's uQ Settings page: no Qt calls, so tests/uq/logic.test.mjs runs them
// with Node.

/// `uqbit config show --json` -> {ok, values: {key: value}, settings: [...]}, or {ok:false, error}.
function parseConfig(result) {
    if (!result || result.error)
        return { ok: false, error: (result && result.error) || "No answer from uqbit" };
    const out = result.output;
    if (!out || !Array.isArray(out.settings))
        return { ok: false, error: "uqbit gave an answer this page doesn't understand" };
    const values = {};
    for (const s of out.settings)
        if (s && typeof s.key === "string")
            values[s.key] = s.value;
    return { ok: true, values: values, settings: out.settings };
}

/// "qbittorrent.desktop" -> "qBittorrent", "org.qbittorrent.qBittorrent.desktop" -> "qBittorrent".
function prettyApp(id) {
    let s = String(id || "").replace(/\.desktop$/, "");
    const known = { qbittorrent: "qBittorrent", "org.qbittorrent.qBittorrent": "qBittorrent",
                    "transmission-gtk": "Transmission", "transmission-qt": "Transmission",
                    "com.transmissionbt.Transmission": "Transmission", "org.kde.ktorrent": "KTorrent",
                    deluge: "Deluge", "org.deluge_torrent.deluge": "Deluge", firefox: "Firefox",
                    "de.haeckerfelix.Fragments": "Fragments" };
    if (known[s])
        return known[s];
    const parts = s.split(".");
    return parts[parts.length - 1] || s;
}

/// `uqbit default status --json` -> {ok, isDefault, summary}.
function parseDefault(result) {
    if (!result || result.error || !result.output)
        return { ok: false, error: (result && result.error) || "No answer from uqbit" };
    const o = result.output;
    const name = id => !id ? "nothing" : id === o.desktop_id ? "uQbit" : prettyApp(id);
    let summary;
    if (o.default)
        summary = "uQbit opens .torrent files and magnet links.";
    else if (o.torrent === o.magnet)
        summary = "Torrent files and magnet links open in " + name(o.torrent) + ".";
    else
        summary = "Torrent files open in " + name(o.torrent) + ", magnet links in " + name(o.magnet) + ".";
    return { ok: true, isDefault: o.default === true, summary: summary };
}

/// `uqbit engine status --json` (+ `uqbit list --json`) -> {ok, installed, running, line, canLogin}.
function engineLine(status, list) {
    if (!status || status.error || !status.output)
        return { ok: false, installed: false, running: false, canLogin: false,
                 line: (status && status.error) || "Checking…" };
    const s = status.output;
    if (!s.installed)
        return { ok: true, installed: false, running: false, canLogin: false,
                 line: "qbittorrent-nox isn't installed. Install it (or qbittorrent-enhanced-nox) to use uQbit." };
    if (!s.running)
        return { ok: true, installed: true, running: false, canLogin: s.systemd === true,
                 line: "Stopped. It starts when you open uQbit." };
    let line = "Running qBittorrent " + String(s.version || "").replace(/^v/, "");
    const t = list && list.output && Array.isArray(list.output.torrents) ? list.output.torrents : null;
    if (t) {
        const dl = t.filter(x => x.progress < 1 && !/^(stopped|paused|error|missing)/.test(x.state)).length;
        const seed = t.filter(x => /UP$|^uploading$/.test(x.state) && !/^(stopped|paused)/.test(x.state)).length;
        const bits = [t.length === 1 ? "1 torrent" : t.length + " torrents"];
        if (dl)
            bits.push(dl + " downloading");
        if (seed)
            bits.push(seed + " seeding");
        line += " · " + bits.join(", ");
    }
    return { ok: true, installed: true, running: true, canLogin: s.systemd === true, line: line };
}

/// The argument `uqbit config set` gets for a switch.
function boolArg(on) {
    return on ? "true" : "false";
}

/// A typed folder: "~/Torrents" or "/data/torrents"; null when it isn't one the page may send.
function cleanFolder(text) {
    const t = String(text || "").trim().replace(/\/+$/, "");
    if (t === "~" || t === "")
        return null;
    return /^~?\/[A-Za-z0-9 ._+@'()\/-]{0,300}$/.test(t) && !/(^|\/)\.\.(\/|$)/.test(t) ? t : null;
}

/// A typed whole number from 0 to max ("" = 0); null when it isn't one.
function cleanNumber(text, max) {
    const t = String(text === undefined || text === null ? "" : text).trim();
    if (t === "")
        return "0";
    if (!/^[0-9]{1,7}$/.test(t))
        return null;
    const n = parseInt(t, 10);
    return n <= max ? String(n) : null;
}

/// A limit for the row under it: 0 -> "No limit", 2048 -> "2 MiB/s".
function limitLabel(kib) {
    const n = Number(kib) || 0;
    if (n <= 0)
        return "No limit";
    if (n >= 1024)
        return (Math.round(n / 102.4) / 10) + " MiB/s";
    return n + " KiB/s";
}

/// The first line of what a failed change said, for the row under it.
function failure(result) {
    if (!result)
        return "No answer from uqbit";
    if (result.cancelled)
        return "";
    const e = String(result.error || "");
    const m = e.match(/uqbit: (.*)/);
    return (m ? m[1] : e).split("\n")[0];
}

/// `uqbit status --json` -> the privacy line: {text, tone: "ok"|"warn"|"off"|"unknown",
/// blocklist}. Same words as the window's sidebar.
function privacyLine(result) {
    if (!result || result.error || !result.output)
        return { text: "", tone: "unknown", blocklist: "" };
    const s = result.output;
    const vpn = s.vpn || {};
    let text, tone;
    if (!vpn.required) {
        text = "No VPN required: torrents use any network.";
        tone = "off";
    } else if (s.protected) {
        text = "Protected: torrents go only through " + vpn.interface + ".";
        tone = "ok";
    } else if (!vpn.up) {
        text = vpn.interface ? "The VPN (" + vpn.interface + ") is down, so torrents send nothing until it is back."
                             : "No VPN is connected, so torrents send nothing until one is.";
        tone = "warn";
    } else if (s.engine !== "running") {
        text = "The engine will only use " + vpn.interface + " when it starts.";
        tone = "ok";
    } else {
        text = "Moving the engine's traffic to " + vpn.interface + "…";
        tone = "warn";
    }
    const b = s.blocklist || {};
    const blocklist = !b.on ? "" : b.updated ? "Updated " + String(b.updated).slice(0, 10) + "; refreshed every week."
                                             : "Not downloaded yet: uQbit gets it when the engine starts.";
    return { text: text, tone: tone, blocklist: blocklist };
}

/// A VPN interface name as typed: "" (detect), a name, or null when it can't be one.
function cleanInterface(text) {
    const t = String(text || "").trim();
    if (t === "")
        return "";
    return /^[A-Za-z0-9_.:@-]{1,15}$/.test(t) ? t : null;
}

/// A typed folder for a setting that can be off: "" -> "" (off), else as cleanFolder.
function optionalFolder(text) {
    return String(text || "").trim() === "" ? "" : cleanFolder(text);
}

/// The queue line under the Torrents card: {downloads, uploads, torrents} -> words.
function queueLine(values) {
    const v = values || {};
    const part = (n, what) => (Number(n) > 0 ? Number(n) + " " + what : "any number " + what);
    if (!(Number(v.max_active_downloads) > 0) && !(Number(v.max_active_uploads) > 0)
            && !(Number(v.max_active_torrents) > 0))
        return "Every torrent runs at once: nothing waits in a queue.";
    return "At once: " + part(v.max_active_downloads, "downloading") + ", " + part(v.max_active_uploads, "seeding")
           + ", " + part(v.max_active_torrents, "in all") + ". The rest wait their turn.";
}

/// The minutes a torrent seeds for, for the row under it: 0 -> "", 90 -> "1 h 30 min".
function minutesLabel(minutes) {
    const n = Number(minutes) || 0;
    if (n <= 0)
        return "";
    const d = Math.floor(n / 1440), h = Math.floor((n % 1440) / 60), m = n % 60;
    return [d ? d + " d" : "", h ? h + " h" : "", m ? m + " min" : ""].filter(s => s !== "").join(" ");
}

/// The line under the tray switches: what uQbit's tray icon does, from the settings.
function trayLine(values) {
    const v = values || {};
    if (!v.close_to_tray && !v.minimize_to_tray && !(v.launch_on_login && v.start_in_tray))
        return "No tray icon: closing the window quits uQbit.";
    return "uQbit shows an icon in the tray while it runs: click it to show or hide the window, or open its menu to pause, resume or quit.";
}

/// The tracker list links in the `tracker_lists` setting (space-separated).
function trackerUrls(value) {
    return String(value || "").split(" ").filter(u => u !== "");
}

/// The setting with one more list link; null when the link isn't an https:// one uqbit takes
/// or there are already 10.
function addTrackerList(value, typed) {
    const url = String(typed || "").trim();
    const have = trackerUrls(value);
    if (!/^https:\/\/[A-Za-z0-9._~:\/?#@!$&'()*+,;=%-]{1,500}$/.test(url) || have.length >= 10)
        return null;
    if (have.indexOf(url) >= 0)
        return null;
    return have.concat([url]).join(" ");
}

/// The setting without that link ("" when none are left).
function removeTrackerList(value, url) {
    return trackerUrls(value).filter(u => u !== url).join(" ");
}

/// `uqbit status --json` -> the line under the tracker lists.
function trackersLine(result) {
    const t = result && result.output && result.output.trackers;
    if (!t || !t.lists || t.lists.length === 0)
        return "No lists: torrents use only their own trackers.";
    if (!t.count)
        return "Not downloaded yet.";
    const when = t.updated ? String(t.updated).slice(0, 10) : "";
    return t.count + " trackers from " + t.lists.length + (t.lists.length === 1 ? " list" : " lists")
           + (t.existing === false ? " are added to new public torrents" : " are kept on your public torrents")
           + (when ? "; updated " + when : "") + ", refreshed daily.";
}

/// The named tracker lists from `uqbit status` ([{id, title, about, on}]); [] before it answers.
function trackerSources(result) {
    const t = result && result.output && result.output.trackers;
    return (t && t.sources) || [];
}

/// The `tracker_sources` value with one list turned on or off, in the lists' own order.
function toggleTrackerSource(sources, id, on) {
    return (sources || []).filter(s => s.id === id ? on : s.on).map(s => s.id).join(" ");
}

/// What the Virus scan card says, from `uqbit status`' scan object.
function scanLine(result) {
    const s = result && result.output && result.output.scan;
    if (!s)
        return "";
    if (!s.scanner)
        return "No virus scanner is installed. Install oysterAV (or ClamAV) and finished downloads are scanned.";
    const by = "Scanned by " + s.scanner_title + (s.scanner === "clamav" ? " (oysterAV isn't installed)" : "") + ". ";
    if (s.threats > 0)
        return by + (s.threats === 1 ? "1 download has a threat: uQbit's window says which." : s.threats + " downloads have a threat: uQbit's window says which.");
    return by + (s.scanned > 0 ? s.scanned + " scanned, no threats." : "Nothing scanned yet.");
}

/// A typed 24-hour time, "8:30" -> "08:30"; null when it isn't one.
function cleanClock(text) {
    const m = /^([01]?[0-9]|2[0-3]):([0-5][0-9])$/.exec(String(text || "").trim());
    return m ? (m[1].length === 1 ? "0" + m[1] : m[1]) + ":" + m[2] : null;
}

/// A typed skip list: names separated by commas, tidied ("*.lnk ,*.scr" -> "*.lnk, *.scr");
/// null when it can't be stored (empty: the switch turns skipping off; each needs a * ? or .).
function cleanPatterns(text) {
    const parts = String(text || "").split(",").map(p => p.trim()).filter(p => p !== "");
    const out = parts.join(", ");
    return out !== "" && out.length <= 400 && /^[A-Za-z0-9*?._][A-Za-z0-9*?._ ,()+@'!&-]*$/.test(out)
           && /[*?.]/.test(out) ? out : null;
}

/// What slow mode's schedule says, for the line under it.
function slowLine(values) {
    if (!values || values.slow_schedule !== true)
        return "Off: slow mode only runs when you turn it on (uQbit's speed button, or uqbit slow on).";
    const days = { every_day: "every day", weekdays: "on weekdays", weekends: "at weekends" };
    const d = days[values.slow_days] || "on " + String(values.slow_days || "").replace(/^./, c => c.toUpperCase()) + "s";
    return "Slow from " + values.slow_from + " to " + values.slow_to + ", " + d + ".";
}

// The choices as the page names them, and the settings that have no row here.
var WORDS = {
    when_threat: [["stop", "warn"], ["On", "Off"]],
    encryption: [["require", "prefer"], ["On", "Off"]],
    when_seeded: [["stop", "remove"], ["Stop it", "Remove it from the list"]],
    content_layout: [["original"], ["As the torrent has them"]],
    slow_days: [["every_day"], ["Every day"]],
    tracker_sources: [["ngosang-best"], [""]],
    download_limit: [["0"], ["No limit"]],
    upload_limit: [["0"], ["No limit"]]
};
var ELSEWHERE = ["webui_port", "blocklist_url", "tracker_lists", "vpn_gateway", "address_check_url"];

/// The rows of the page that aren't at their default, {key: the default in words}, from the
/// settings `config show` lists: Settings marks them.
function changed(settings) {
    const all = UqPage.changedFrom(settings, WORDS), value = {}, out = {};
    for (const s of settings || [])
        if (s)
            value[s.key] = s.value;
    for (const key in all) {
        // Rows shown only while the switch above them is on.
        const hidden = (value.slow_schedule !== true && /^slow_(from|to|days)$/.test(key))
            || (value.vpn_only !== true && key === "vpn_interface");
        if (!hidden && ELSEWHERE.indexOf(key) < 0)
            out[key] = all[key];
    }
    return out;
}

/// The default of `key` as `setKey` takes it.
function defaultArg(settings, key) {
    return UqPage.defaultArg(settings, key);
}
