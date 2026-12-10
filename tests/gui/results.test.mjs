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
