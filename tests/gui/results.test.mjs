// Tests for the search results' helpers (qml/results.js).
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

import { loadLogic } from "../uq/load-logic.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const R = loadLogic(join(here, "..", "..", "qml", "results.js"));

const results = [
  { name: "Ubuntu 24.04 desktop amd64", size: 6e9, seeds: 900, leechers: 40, site: "a.org", engine: "a" },
  { name: "Ubuntu 24.04 server", size: 3e9, seeds: 50, leechers: 300, site: "b.org", engine: "b" },
  { name: "Something else entirely", size: 1e9, seeds: 2000, leechers: 10, site: "b.org", engine: "b" },
  { name: "Ubuntu 24.04 dead copy", size: 5e9, seeds: 0, leechers: 0, site: "b.org", engine: "b" },
  { name: "Ubuntu unknown counts", size: -1, seeds: -1, leechers: -1, site: "", engine: "c" },
];

test("relevance counts the words searched for", () => {
  assert.equal(R.relevance("Ubuntu.24.04-Desktop", "ubuntu desktop"), 1);
  assert.equal(R.relevance("Ubuntu server", "ubuntu desktop"), 0.5);
  assert.equal(R.relevance("anything", ""), 1);
  assert.equal(R.relevance("Ubuntu", "ubu"), 1);
});

test("sources: best first, one recommended", () => {
  const s = R.sources(results);
  assert.deepEqual(s.map((x) => x.id), ["a.org", "b.org", "c"]);
  assert.equal(s[0].recommended, true);
  assert.ok(s.slice(1).every((x) => !x.recommended));
  assert.equal(s[1].count, 3);
  assert.equal(s[1].seeds, 2050);
  assert.equal(s[1].alive, 2);
  assert.equal(s[2].seeds, 0, "unknown counts count as none");
  // One source alone isn't "recommended" over anything.
  assert.equal(R.sources(results.slice(0, 1))[0].recommended, false);
  assert.deepEqual(R.sources([]), []);
  assert.equal(R.sourceLine({ id: "b.org", count: 3, seeds: 2050 }), "b.org · 3 results · 2.0k seeds");
  assert.equal(R.sourceLine({ id: "x", count: 1, seeds: 1 }), "x · 1 result · 1 seed");
});

test("view sorts, keeps each row's index, and marks the stand-outs", () => {
  const best = R.view(results, { sort: "best", query: "ubuntu desktop" });
  assert.equal(best[0].name, "Ubuntu 24.04 desktop amd64", "the match with seeds beats a better seeded non-match");
  assert.deepEqual(best[0].badges, ["top"]);
  assert.equal(best[0].recommended, true);
  const bySeeds = R.view(results, { sort: "seeds", query: "ubuntu" });
  assert.deepEqual(bySeeds.map((r) => r.index), [2, 0, 1, 3, 4]);
  assert.ok(bySeeds[0].badges.includes("seeds"));
  assert.ok(R.view(results, { sort: "leechers" })[0].badges.includes("leechers"));
  assert.deepEqual(R.view(results, { sort: "seeds", reverse: true }).map((r) => r.index), [3, 4, 1, 0, 2]);
  assert.deepEqual(R.view(results, { sort: "size" }).map((r) => r.index), [0, 3, 1, 2, 4]);
  assert.equal(R.view(results, { sort: "name" })[0].name, "Something else entirely");
  assert.deepEqual(R.view(results, { sort: "source" }).map((r) => r.index), [0, 2, 1, 3, 4]);
  assert.equal(R.view(results, { sort: "nonsense" }).length, 5, "an unknown sort is Best match");
});

test("view filters by source and hides dead ones", () => {
  const b = R.view(results, { source: "b.org", sort: "seeds" });
  assert.deepEqual(b.map((r) => r.index), [2, 1, 3]);
  assert.ok(b[0].badges.includes("seeds"), "stand-outs are among the rows shown");
  assert.ok(b[1].badges.includes("leechers"));
  assert.deepEqual(R.view(results, { hideDead: true }).map((r) => r.index).sort(), [0, 1, 2]);
  assert.deepEqual(R.view([results[0]], {})[0].badges, [], "one row has nothing to stand out from");
  assert.deepEqual(R.view(undefined, {}), []);
});

test("badge labels and sorts", () => {
  assert.equal(R.badgeLabel("top"), "Best match");
  assert.equal(R.badgeLabel("seeds"), "Most seeds");
  assert.equal(R.badgeLabel("leechers"), "Most leechers");
  assert.equal(R.sorts[0].id, "best");
});

test("hashOf reads a magnet link's hex hash", () => {
  assert.equal(R.hashOf("magnet:?xt=urn:btih:08ADA5A7A6183AAE1E09D831DF6748D566095A10&dn=x"), "08ada5a7a6183aae1e09d831df6748d566095a10");
  assert.equal(R.hashOf("https://example.org/t/1"), "");
  assert.equal(R.hashOf("magnet:?xt=urn:btih:short"), "");
});

const many = [
  { name: "Show S02E01 1080p WEB", size: 2 * 2 ** 30, seeds: 120, leechers: 4, site: "a.org", engine: "a", date: 1000000, sites: ["a.org", "b.org"] },
  { name: "Show S02E01 720p CAM", size: 0.5 * 2 ** 30, seeds: 300, leechers: 9, site: "b.org", engine: "b", date: 3000000, sites: ["b.org"] },
  { name: "Show Season 2 complete 2160p", size: 60 * 2 ** 30, seeds: 3, leechers: 1, site: "b.org", engine: "b", date: 0, sites: ["b.org"] },
  { name: "Show S02E01 size unknown", size: -1, seeds: 40, leechers: 0, site: "a.org", engine: "a", date: 2000000, sites: ["a.org"] },
];

test("the filter box: words, minus words, quoted phrases", () => {
  assert.deepEqual(R.parseFilter(' 1080p -CAM "season 2" -"web dl" '), { need: ["1080p", "season 2"], avoid: ["cam", "web dl"] });
  assert.deepEqual(R.parseFilter(""), { need: [], avoid: [] });
  assert.deepEqual(R.parseFilter("-"), { need: [], avoid: [] });
  const names = (o) => R.view(many, o).map((r) => r.index).sort();
  assert.deepEqual(names({ filter: "s02e01 -cam" }), [0, 3]);
  assert.deepEqual(names({ filter: '"season 2"' }), [2]);
  assert.deepEqual(names({ filter: "nothing-like-it" }), []);
});

test("seeds and size filters; an unknown size stays", () => {
  const names = (o) => R.view(many, o).map((r) => r.index).sort();
  assert.deepEqual(names({ minSeeds: 50 }), [0, 1]);
  assert.deepEqual(names({ minSize: R.gigabytes("1"), maxSize: R.gigabytes("10") }), [0, 3]);
  assert.deepEqual(names({ maxSize: R.gigabytes("1,5") }), [1, 3]);
  assert.equal(R.gigabytes("abc"), 0);
  assert.equal(R.gigabytes(""), 0);
  assert.equal(R.filtersOn({ filter: " ", minSeeds: 0, minSize: 0, maxSize: 0, source: "" }), 0);
  assert.equal(R.filtersOn({ filter: "x", minSeeds: 5, minSize: 1, maxSize: 0, source: "a" }), 4);
});

test("newest first, with undated results last", () => {
  assert.deepEqual(R.view(many, { sort: "date" }).map((r) => r.index), [1, 3, 0, 2]);
  assert.equal(R.ago(0, 5000000), "");
  assert.equal(R.ago(1000, 1000 + 3600), "today");
  assert.equal(R.ago(1000, 1000 + 86400 * 1.5), "yesterday");
  assert.equal(R.ago(1000, 1000 + 86400 * 9), "9 days ago");
  assert.equal(R.ago(1000, 1000 + 86400 * 100), "3 months ago");
  assert.equal(R.ago(1000, 1000 + 86400 * 800), "2 years ago");
});

test("a torrent found on two sites counts for both, and shows both", () => {
  const s = R.sources(many);
  assert.equal(s.find((x) => x.id === "a.org").count, 2);
  assert.equal(s.find((x) => x.id === "b.org").count, 3);
  assert.deepEqual(R.view(many, { source: "b.org" }).map((r) => r.index).sort(), [0, 1, 2]);
  assert.equal(R.sourceText(many[0]), "a.org and 1 more");
  assert.equal(R.sourceText(many[1]), "b.org");
  assert.equal(R.sourceText({ site: "", engine: "c" }), "c");
});

test("plugins that sent nothing, the summary line and the history", () => {
  const plugins = [{ name: "a", fullName: "Site A", enabled: true }, { name: "b", fullName: "Site B", enabled: true },
                   { name: "c", fullName: "Site C", enabled: true }, { name: "d", fullName: "Off", enabled: false }];
  assert.deepEqual(R.silent(plugins, many, ""), ["Site C"]);
  assert.deepEqual(R.silent(plugins, many, "a"), []);
  // A plugin whose every result was a repeat of another's did answer.
  assert.deepEqual(R.silent(plugins, [{ engine: "a", engines: ["a", "c"] }], ""), ["Site B"]);
  assert.deepEqual(R.silent(plugins, [], "c"), ["Site C"]);
  assert.equal(R.summary(40, 40, 40, []), "40 found");
  assert.equal(R.summary(1600, 600, 12, ["Site C"]), "1600 found, 600 kept (repeats merged) · showing 12 · nothing from Site C");
  assert.match(R.summary(5000, 1000, 1000, []), /best seeded first/);
  assert.deepEqual(R.remember(["b", "A", "c"], " a "), ["a", "b", "c"]);
  assert.deepEqual(R.remember(["x"], ""), ["x"]);
  assert.equal(R.remember(Array.from({ length: 20 }, (_, i) => "q" + i), "new").length, 15);
});
