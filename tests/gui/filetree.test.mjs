// Tests for the add sheet's content picker helpers (qml/filetree.js).
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import { loadLogic } from "../uq/load-logic.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const T = loadLogic(join(here, "..", "..", "qml", "filetree.js"));

const files = [
  { path: "Show/S01/e01.mkv", size: 700, index: 0 },
  { path: "Show/S01/e02.mkv", size: 800, index: 1 },
  { path: "Show/extras/sample.mkv", size: 50, index: 2 },
  { path: "Show/readme.txt", size: 1, index: 3 },
];

test("summary counts what is picked", () => {
  assert.deepEqual(T.summary(files, [1, 1, 1, 1]), { count: 4, chosen: 4, size: 1551, chosenSize: 1551 });
  assert.deepEqual(T.summary(files, [1, 0, 6, 0]), { count: 4, chosen: 2, size: 1551, chosenSize: 750 });
  assert.equal(T.summary([], []).count, 0);
});

test("rows: folders first, small torrents open, sizes and states", () => {
  const r = T.rows(files, [1, 0, 1, 1], {}, "");
  // Folders before files, by name whatever the case.
  assert.deepEqual(r.map((x) => x.key), ["d:Show", "d:Show/extras", "f:Show/extras/sample.mkv", "d:Show/S01",
                                         "f:Show/S01/e01.mkv", "f:Show/S01/e02.mkv", "f:Show/readme.txt"]);
  const show = r[0];
  assert.equal(show.size, 1551);
  assert.equal(show.chosenSize, 751);
  assert.equal(show.state, 1);
  const s01 = r.find((x) => x.key === "d:Show/S01");
  assert.equal(s01.depth, 1);
  assert.deepEqual(s01.files, [0, 1]);
  assert.equal(r.find((x) => x.key === "f:Show/S01/e02.mkv").state, 0);
});

test("rows: a closed folder hides its files", () => {
  const r = T.rows(files, [1, 1, 1, 1], { "Show/S01": false }, "");
  assert.ok(!r.some((x) => x.key === "f:Show/S01/e01.mkv"));
  assert.equal(r.find((x) => x.key === "d:Show/S01").open, false);
});

test("rows: big torrents open only the top folder", () => {
  const many = [];
  for (let i = 0; i < 60; ++i) many.push({ path: "Top/d" + (i % 3) + "/f" + i, size: 1, index: i });
  const r = T.rows(many, new Array(60).fill(1), {}, "");
  assert.equal(r.length, 4); // Top and its three folders, closed
});

test("rows: a filter lists matching files flat", () => {
  const r = T.rows(files, [1, 1, 1, 1], {}, "MKV");
  assert.equal(r.length, 3);
  assert.equal(r[0].depth, 0);
  assert.equal(r[0].name, "Show/S01/e01.mkv");
});

test("priorities: mixed, skipped and set", () => {
  const r = T.rows(files, [6, 7, 0, 1], {}, "");
  assert.equal(r[0].prio, -1);
  assert.equal(r.find((x) => x.key === "d:Show/extras").prio, 0);
  assert.equal(r.find((x) => x.key === "d:Show/S01").prio, -1);
  assert.deepEqual(T.setPriority([1, 1, 1, 1], [0, 2, 9], 6), [6, 1, 6, 1]);
  assert.equal(T.prioLabel(7), "Maximum");
  assert.equal(T.prioLabel(-1), "Mixed");
});

test("swarm and metadata lines", () => {
  assert.equal(T.swarmLine({ seeds: 1234, leechers: 1, source: "a.org" }), "1,234 seeds · 1 leech, as a.org lists them");
  assert.equal(T.swarmLine({ seeds: -1, leechers: -1 }), "");
  assert.equal(T.swarmLine({}), "");
  assert.equal(T.metaLine({ ok: true, meta: "fetching", kind: "magnet", since: 100 }, 110), "Asking peers for its file list…");
  assert.match(T.metaLine({ ok: true, meta: "fetching", kind: "url", since: 100 }, 140), /^Getting the torrent… no answer yet \(40 s\)/);
  assert.equal(T.metaLine({ ok: false, error: "Already in your list" }, 0), "Already in your list");
  assert.equal(T.metaLine({ ok: true, meta: "ready" }, 0), "");
});

test("rows: the largest first, folders still above files", () => {
  const r = T.rows(files, [1, 1, 1, 1], {}, "", true);
  assert.deepEqual(r.map((x) => x.name), ["Show", "S01", "e02.mkv", "e01.mkv", "extras", "sample.mkv", "readme.txt"]);
  assert.deepEqual(T.rows(files, [1, 1, 1, 1], {}, "mkv", true).map((x) => x.size), [800, 700, 50]);
});

test("kinds: files grouped by what they are, with what is picked", () => {
  assert.equal(T.kindOf("A/b/Film.MKV"), "video");
  assert.equal(T.kindOf("a/subs.en.srt"), "subs");
  assert.equal(T.kindOf("noext"), "other");
  assert.equal(T.kindOf(".hidden"), "other");
  const k = T.kindList(files, [1, 0, 0, 1]);
  assert.deepEqual(k.map((x) => [x.id, x.count, x.size, x.state]), [["video", 3, 1550, 1], ["text", 1, 1, 2]]);
  assert.deepEqual(k[0].files, [0, 1, 2]);
  assert.deepEqual(T.kindList([], []), []);
});

test("folders used before: newest first, no repeats, eight at most", () => {
  assert.deepEqual(T.rememberFolder(["~/a", "~/b"], " ~/b "), ["~/b", "~/a"]);
  assert.deepEqual(T.rememberFolder(["~/a"], ""), ["~/a"]);
  assert.equal(T.rememberFolder(["1", "2", "3", "4", "5", "6", "7", "8"], "9").length, 8);
});
