// Tests for the window's pure helpers (qml/logic.js).
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import { loadLogic } from "../uq/load-logic.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const L = loadLogic(join(here, "..", "..", "qml", "logic.js"));

test("bytes and speed", () => {
  assert.equal(L.bytes(0), "0 B");
  assert.equal(L.bytes(1023), "1023 B");
  assert.equal(L.bytes(1536), "1.50 KB");
  assert.equal(L.bytes(180 * 1024 * 1024), "180 MB");
  assert.equal(L.bytes(40 * 1024 * 1024), "40.0 MB");
  assert.equal(L.bytes(3 * 1024 ** 4), "3.00 TB");
  assert.equal(L.bytes("x"), "0 B");
  assert.equal(L.speed(0), "");
  assert.equal(L.speed(263 * 1024), "263 KB/s");
});

test("eta", () => {
  assert.equal(L.eta(8640000), "");
  assert.equal(L.eta(-1), "");
  assert.equal(L.eta(0.2), "1 s");
  assert.equal(L.eta(45), "45 s");
  assert.equal(L.eta(600), "10 min");
  assert.equal(L.eta(3600), "1 h");
  assert.equal(L.eta(7500), "2 h 5 min");
  assert.equal(L.eta(86400 * 3), "3 days");
});

test("percent and ratio", () => {
  assert.equal(L.percent(0), "0.0%");
  assert.equal(L.percent(0.4567), "45.6%");
  assert.equal(L.percent(0.9999), "99.9%");
  assert.equal(L.percent(1), "100%");
  assert.equal(L.ratio(1.234), "1.23");
  assert.equal(L.ratio(-1), "∞");
  assert.equal(L.ratio(1e9), "∞");
});

test("state labels and tones", () => {
  assert.equal(L.stateLabel("stalledDL", 0.3), "Waiting for peers");
  assert.equal(L.stateLabel("stoppedUP", 1), "Finished");
  assert.equal(L.stateLabel("pausedDL", 0.2), "Stopped");
  assert.equal(L.stateLabel("metaDL", 0), "Getting info");
  assert.equal(L.stateLabel("weird", 1), "Finished");
  assert.equal(L.stateTone("error", "error"), "error");
  assert.equal(L.stateTone("seeding", "uploading"), "success");
  assert.equal(L.stateTone("downloading", "stalledDL"), "warning");
  assert.equal(L.stateTone("downloading", "downloading"), "accent");
  assert.equal(L.isRunning("stopped"), false);
  assert.equal(L.isRunning("seeding"), true);
});

test("summary", () => {
  const mb = 1024 * 1024;
  assert.equal(L.summary({ progress: 0.5, size: 100 * mb, downloaded: 50 * mb, dlspeed: mb, upspeed: 0, eta: 50 }),
    "50.0 MB of 100 MB  ·  ↓ 1.00 MB/s  ·  50 s left");
  assert.equal(L.summary({ progress: 1, size: 40 * mb, downloaded: 40 * mb, dlspeed: 0, upspeed: 2048, ratio: 0.5 }),
    "40.0 MB  ·  ↑ 2.00 KB/s  ·  ratio 0.50");
  assert.equal(L.summary({ progress: 0, size: 0 }), "Getting its details from peers…");
});

test("torrentInputs picks magnets, torrent URLs and files", () => {
  assert.deepEqual(L.torrentInputs([
    "magnet:?xt=urn:btih:abc&dn=x\nhttps://example.org/a.torrent\nhello",
    "file:///home/me/x.torrent", "file:///home/me/x.iso", "https://example.org/page"
  ]), ["magnet:?xt=urn:btih:abc&dn=x", "https://example.org/a.torrent", "file:///home/me/x.torrent"]);
  assert.deepEqual(L.torrentInputs([]), []);
  assert.deepEqual(L.torrentInputs(undefined), []);
});

test("filters and their empty text", () => {
  assert.deepEqual(L.filters.map((f) => f.id), ["all", "downloading", "seeding", "finished", "stopped", "error"]);
  for (const f of L.filters)
    assert.notEqual(L.emptyText(f.id, false), "", f.id);
  assert.match(L.emptyText("all", true), /name/);
});

test("titles, dates, names, trackers", () => {
  assert.equal(L.windowTitle(0, 0), "uQbit");
  assert.equal(L.windowTitle(2048, 0), "uQbit — ↓ 2.00 KB/s");
  assert.equal(L.date(0), "");
  assert.match(L.date(1795300000), /^\d{1,2} [A-Z][a-z]{2} 20\d\d, \d\d:\d\d$/);
  assert.equal(L.baseName("a/b/c.mkv"), "c.mkv");
  assert.equal(L.baseName("c.mkv"), "c.mkv");
  assert.equal(L.trackerStatus(2), "Working");
  assert.equal(L.trackerStatus(9), "");
});

test("privacy status in words", () => {
  assert.equal(L.protection({}).level, "off");
  assert.equal(L.protection({ required: false, protected: false }).title, "No VPN required");
  const ok = L.protection({ required: true, protected: true, up: true, bound: true, interface: "wg0" });
  assert.equal(ok.level, "ok");
  assert.match(ok.detail, /wg0/);
  const down = L.protection({ required: true, protected: false, up: false, bound: true, interface: "wg0" });
  assert.equal(down.level, "warn");
  assert.match(down.title, /paused/);
  assert.match(L.protection({ required: true, up: false, interface: null }).detail, /a VPN connects/);
  assert.match(L.protection({ required: true, up: true, bound: false, interface: "tun0" }).title, /Binding/);
});

test("port through the VPN and address check in words", () => {
  assert.match(L.forwardLine({}).text, /port forwarding/);
  assert.match(L.forwardLine({ on: true, port: 51234, interface: "wg0" }).text, /Port 51234 is open through wg0/);
  const refused = L.forwardLine({ on: true, port: 0, error: "this VPN server doesn't allow port forwarding" });
  assert.equal(refused.warn, true);
  assert.match(refused.text, /No port yet: this VPN/);
  assert.match(L.forwardLine({ on: true, port: 0 }).text, /Asking/);
  assert.match(L.addressLine({}, "https://icanhazip.com/x?y").text, /Asks icanhazip\.com which/);
  assert.doesNotMatch(L.addressLine({}, "").text, /Asks/);
  assert.equal(L.addressLine({ busy: true }).text, "Checking…");
  const leak = L.addressLine({ level: "warn", title: "Peers see your home address", detail: "Torrents last used 198.51.100.7." });
  assert.equal(leak.warn, true);
  assert.match(leak.text, /^Peers see your home address\. Torrents last used/);
});

test("search result lines and categories", () => {
  assert.equal(L.resultLine({ size: 1536, seeds: 12, leechers: 1, site: "example.org" }),
    "1.50 KB · 12 seeds · 1 leecher");
  assert.equal(L.resultLine({ size: -1, seeds: 1, leechers: -1, site: "" }), "1 seed · ? leechers");
  assert.equal(L.categories[0].id, "all");
  assert.ok(L.categories.some((c) => c.id === "tv"));
});

test("categories a picker offers", () => {
  assert.deepEqual(L.categoryChoices([{ name: "Linux ISOs" }, { name: "TV" }], ["Films", "TV"], ""), ["Linux ISOs", "TV", "Films"]);
  assert.deepEqual(L.categoryChoices([], ["Films"], "Old one"), ["Films", "Old one"]);
  assert.deepEqual(L.categoryChoices(undefined, undefined, ""), []);
});

test("what a scan said", () => {
  assert.deepEqual(L.scanSaid(undefined), { tone: "muted", text: "" });
  assert.deepEqual(L.scanSaid({ verdict: "clean", text: "No threats found (oysterAV)" }), { tone: "success", text: "No threats found (oysterAV)" });
  assert.equal(L.scanSaid({ verdict: "threat", text: "x" }).tone, "error");
  assert.equal(L.scanSaid({ verdict: "error", text: "x" }).tone, "warning");
  assert.equal(L.scanSaid({ verdict: "scanning", text: "x" }).tone, "muted");
});

test("the tracker lists' line", () => {
  assert.equal(L.trackersLine(null, ""), "");
  assert.equal(L.trackersLine({ updating: true, count: 20 }, ""), "Downloading the lists…");
  assert.equal(L.trackersLine({ error: "couldn't download x", count: 20 }, ""), "couldn't download x");
  assert.match(L.trackersLine({ count: 0, sources: [{ on: false }] }, ""), /^No list is on/);
  assert.match(L.trackersLine({ count: 0, sources: [{ on: true }] }, ""), /haven't been downloaded/);
  assert.equal(L.trackersLine({ count: 20 }, "today"), "20 trackers, updated today. They refresh every day.");
  assert.equal(L.trackersLine({ count: 1 }, ""), "1 tracker. They refresh every day.");
});

test("storage line in the add sheet", () => {
  const disk = { ok: true, free: 10 * 1024 ** 3, total: 100 * 1024 ** 3, root: "/home" };
  assert.deepEqual(L.storageLine(2 * 1024 ** 3, false, disk),
    { text: "2.00 GB to download · 10.0 GB free of 100 GB on /home", short: false });
  assert.equal(L.storageLine(2 * 1024 ** 3, true, disk).text.startsWith("About 2.00 GB"), true);
  assert.deepEqual(L.storageLine(0, false, disk), { text: "10.0 GB free of 100 GB on /home", short: false });
  const big = L.storageLine(20 * 1024 ** 3, false, disk);
  assert.equal(big.short, true);
  assert.ok(big.text.endsWith("It won't fit."));
  assert.equal(L.storageLine(1, false, { ok: false }).short, false);
});

test("innerPath drops the torrent's own folder", () => {
  assert.equal(L.innerPath("Show/S01/e01.mkv"), "S01/e01.mkv");
  assert.equal(L.innerPath("single.iso"), "single.iso");
  assert.equal(L.innerPath(""), "");
});

test("queue pill and limits line", () => {
  assert.equal(L.statePill("queuedDL", 0.2, 3, false), "Queued #3");
  assert.equal(L.statePill("queuedDL", 0.2, 0, false), "Queued");
  assert.equal(L.statePill("forcedDL", 0.2, 0, true), "Downloading (forced)");
  assert.equal(L.statePill("forcedUP", 1, 0, true), "Seeding (forced)");
  assert.equal(L.statePill("downloading", 0.2, 2, false), "Downloading");
  assert.equal(L.limitsLine({ download: 0, upload: 0, ratio: -2, minutes: -2 }), "As in Settings");
  assert.equal(L.limitsLine({ download: 500, upload: 50, ratio: 2, minutes: -2 }),
               "Down 500 KiB/s, up 50 KiB/s, seeds to ratio 2");
  assert.equal(L.limitsLine({ download: 0, upload: 0, ratio: -1, minutes: 90 }),
               "No ratio limit, seeds for 1 h 30 min");
  assert.equal(L.limitsLine({ download: 0, upload: 0, ratio: 1.5, minutes: -1 }),
               "Seeds to ratio 1.5, no time limit");
  assert.equal(L.minutesWords(120), "2 h");
  assert.equal(L.minutesWords(45), "45 min");
});

test("graph scale", () => {
  assert.equal(L.graphTop([], "speed"), 10 * 1024);
  assert.equal(L.graphTop([0, 3, 2], "count"), 5);
  assert.equal(L.graphTop([0, 12], "count"), 20);
  assert.equal(L.graphTop([150000, 90000], "speed"), 200 * 1024);
  assert.equal(L.graphTop([500 * 1024], "speed"), 500 * 1024);
  assert.equal(L.graphTop([3 * 1024 * 1024], "speed"), 5000 * 1024);
});
