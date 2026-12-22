.pragma library
// Pure helpers for search results: how they are ordered and filtered, the sources they came from,
// and which ones to point out. No Qt calls, so tests/gui/results.test.mjs runs them with Node.
//
// A result is App.searchResults' {name, url, size, seeds, leechers, site, engine, page, date,
// sites}. Plugins say -1 for a count they don't know: that counts as 0 here, and shows as "?".
// `date` is when the site published it (seconds; 0 when it doesn't say), `sites` every source
// that had the same torrent and `engines` the plugins that found it.

/// The orders the Sort box offers. `desc`: biggest (or best) first unless turned around.
var sorts = [
    { id: "best", label: "Best match", desc: true },
    { id: "seeds", label: "Seeds", desc: true },
    { id: "leechers", label: "Leechers", desc: true },
    { id: "size", label: "Size", desc: true },
    { id: "date", label: "Newest", desc: true },
    { id: "name", label: "Name", desc: false },
    { id: "source", label: "Source", desc: false },
];

function count(v) {
    const n = Number(v);
    return isFinite(n) && n > 0 ? n : 0;
}

/// Where a result came from: its site, else the plugin's name.
function sourceOf(r) {
    return String((r && (r.site || r.engine)) || "");
}

/// Every source that had the result (the same torrent on several sites is one result).
function sourcesOf(r) {
    return r && r.sites && r.sites.length ? r.sites.map(String) : (sourceOf(r) ? [sourceOf(r)] : []);
}

/// What the "Filter these results" box asks for: every word (or "quoted phrase") must be in the
/// name, and none of the ones written with a minus in front. {need: [], avoid: []}, lower-case.
function parseFilter(text) {
    const out = { need: [], avoid: [] };
    for (const m of String(text || "").toLowerCase().match(/-?"[^"]+"|[^\s"]+/g) || []) {
        const minus = m[0] === "-";
        const term = (minus ? m.slice(1) : m).replace(/^"|"$/g, "");
        if (term !== "")
            (minus ? out.avoid : out.need).push(term);
    }
    return out;
}

function passes(name, filter) {
    const n = String(name || "").toLowerCase();
    return filter.need.every(t => n.indexOf(t) >= 0) && !filter.avoid.some(t => n.indexOf(t) >= 0);
}

/// "1.5" (GB, as typed in a size box) in bytes; 0 for empty or anything that isn't a size.
function gigabytes(text) {
    const n = Number(String(text || "").trim().replace(",", "."));
    return isFinite(n) && n > 0 ? n * 1024 * 1024 * 1024 : 0;
}

/// How many of the filters are in use (the Clear button shows when any is).
function filtersOn(o) {
    return (String(o.filter || "").trim() !== "" ? 1 : 0) + (count(o.minSeeds) > 0 ? 1 : 0)
        + (count(o.minSize) > 0 ? 1 : 0) + (count(o.maxSize) > 0 ? 1 : 0) + (o.source ? 1 : 0);
}

/// How long ago a result was published, in words; "" when the site didn't say.
function ago(date, now) {
    const d = (count(now) - count(date)) / 86400;
    if (count(date) === 0 || d < -1)
        return "";
    const n = (v, word) => Math.floor(v) + " " + word + (Math.floor(v) === 1 ? "" : "s") + " ago";
    return d < 1 ? "today" : d < 2 ? "yesterday" : d < 60 ? n(d, "day") : d < 730 ? n(d / 30.44, "month") : n(d / 365.25, "year");
}

/// The plugins that were asked and sent nothing back, by name: sites go away, and a plugin that
/// has stopped working looks just like one with no matches.
function silent(plugins, results, asked) {
    const heard = {};
    for (const r of results || [])
        for (const e of r.engines && r.engines.length ? r.engines : [r.engine])
            heard[String(e || "")] = true;
    return (plugins || []).filter(p => p.enabled && (!asked || asked === p.name) && !heard[p.name])
        .map(p => p.fullName || p.name);
}

/// The past searches with `text` put first: no repeats (whatever the case), the newest 15.
function remember(history, text) {
    const t = String(text || "").trim();
    const rest = (history || []).filter(h => h.toLowerCase() !== t.toLowerCase());
    return (t === "" ? rest : [t].concat(rest)).slice(0, 15);
}

function words(text) {
    return String(text || "").toLowerCase().split(/[\s._\-\[\](){}+,:;'"!?/\\|]+/).filter(w => w !== "");
}

/// How much of what was searched for the name has: 1 when every word is there, 0 when none is.
function relevance(name, query) {
    const want = words(query);
    if (want.length === 0)
        return 1;
    const have = words(name);
    return want.filter(w => have.some(h => h === w || (w.length > 2 && h.indexOf(w) === 0))).length / want.length;
}

/// How alive a torrent looks: grows with its seeds (slower and slower), and a bit with how many of
/// its peers are seeds. 0 without seeds.
function health(r) {
    const s = count(r.seeds), l = count(r.leechers);
    return s === 0 ? 0 : Math.log2(1 + s) * (0.7 + 0.3 * s / (s + l));
}

function median(list) {
    if (list.length === 0)
        return 0;
    const a = list.slice().sort((x, y) => x - y);
    const m = Math.floor(a.length / 2);
    return a.length % 2 ? a[m] : (a[m - 1] + a[m]) / 2;
}

/// The sources the results came from, best first: [{id, count, seeds, leechers, alive, score,
/// recommended}]. A source scores by its typical (median) seeds and by how few of its results are
/// dead. The best one is `recommended`, when there is more than one source and it has live results.
function sources(results) {
    const by = {};
    for (const r of results || []) {
        for (const id of sourcesOf(r).length ? sourcesOf(r) : [""]) {
            const s = by[id] || (by[id] = { id: id, count: 0, seeds: 0, leechers: 0, alive: 0, list: [] });
            s.count++;
            s.seeds += count(r.seeds);
            s.leechers += count(r.leechers);
            if (count(r.seeds) > 0)
                s.alive++;
            s.list.push(count(r.seeds));
        }
    }
    const out = Object.keys(by).map(k => {
        const s = by[k];
        const score = Math.log2(1 + median(s.list)) + 2 * s.alive / s.count + Math.log2(1 + s.alive) / 4;
        return { id: s.id, count: s.count, seeds: s.seeds, leechers: s.leechers, alive: s.alive,
                 score: Math.round(score * 1000) / 1000, recommended: false };
    });
    out.sort((a, b) => b.score - a.score || b.seeds - a.seeds || a.id.localeCompare(b.id));
    if (out.length > 1 && out[0].alive > 0)
        out[0].recommended = true;
    return out;
}

function compare(sort, a, b) {
    switch (sort) {
    case "seeds": return count(a.seeds) - count(b.seeds) || count(a.leechers) - count(b.leechers);
    case "leechers": return count(a.leechers) - count(b.leechers) || count(a.seeds) - count(b.seeds);
    case "size": return count(a.size) - count(b.size);
    case "date": return count(a.date) - count(b.date) || count(a.seeds) - count(b.seeds);
    case "name": return String(a.name).localeCompare(String(b.name), undefined, { sensitivity: "base", numeric: true });
    case "source": return sourceOf(a).localeCompare(sourceOf(b)) || count(b.seeds) - count(a.seeds);
    default: return a.score - b.score || count(a.seeds) - count(b.seeds);
    }
}

/// What the list shows. `opts`: {sort (an id of `sorts`), reverse, source ("" for all), hideDead,
/// query, filter (parseFilter's text), minSeeds, minSize and maxSize (bytes; 0 for none; a result
/// of unknown size stays)}. Each row is the result plus `index` (its place in App.searchResults, for addResult and
/// openPage), `score`, `badges` (["top", "seeds", "leechers"]: the best match, the most seeded,
/// the most leeched of the rows shown) and `recommended` (it is from the recommended source).
function view(results, opts) {
    const o = opts || {};
    const srcs = sources(results);
    const rec = srcs.length && srcs[0].recommended ? srcs[0].id : "";
    let rows = (results || []).map((r, i) => {
        const fromRec = rec !== "" && sourcesOf(r).indexOf(rec) >= 0;
        const score = health(r) * (0.2 + 0.8 * relevance(r.name, o.query)) + (fromRec ? 0.5 : 0);
        return Object.assign({}, r, { index: i, score: score, badges: [], recommended: fromRec });
    });
    if (o.source)
        rows = rows.filter(r => sourcesOf(r).indexOf(o.source) >= 0);
    const least = Math.max(count(o.minSeeds), o.hideDead ? 1 : 0);
    if (least > 0)
        rows = rows.filter(r => count(r.seeds) >= least);
    if (count(o.minSize) > 0)
        rows = rows.filter(r => count(r.size) === 0 || count(r.size) >= count(o.minSize));
    if (count(o.maxSize) > 0)
        rows = rows.filter(r => count(r.size) === 0 || count(r.size) <= count(o.maxSize));
    const filter = parseFilter(o.filter);
    if (filter.need.length || filter.avoid.length)
        rows = rows.filter(r => passes(r.name, filter));
    const mark = (key, badge) => {
        let best = null;
        for (const r of rows)
            if (count(r[key]) > 0 && (!best || count(r[key]) > count(best[key])))
                best = r;
        if (best)
            best.badges.push(badge);
    };
    let top = null;
    for (const r of rows)
        if (r.score > 0 && (!top || r.score > top.score))
            top = r;
    if (top && rows.length > 1)
        top.badges.push("top");
    if (rows.length > 1) {
        mark("seeds", "seeds");
        mark("leechers", "leechers");
    }
    const sort = sorts.some(s => s.id === o.sort) ? o.sort : "best";
    const desc = sorts.find(s => s.id === sort).desc !== !!o.reverse;
    rows.sort((a, b) => (desc ? -1 : 1) * compare(sort, a, b) || a.index - b.index);
    return rows;
}

/// A badge's words.
function badgeLabel(b) {
    return b === "top" ? "Best match" : b === "seeds" ? "Most seeds" : b === "leechers" ? "Most leechers" : "";
}

/// A source chip's line: "piratebay · 42 results · 1.2k seeds".
function sourceLine(s) {
    const k = n => n >= 10000 ? Math.round(n / 1000) + "k" : n >= 1000 ? (n / 1000).toFixed(1) + "k" : String(n);
    return s.id + " · " + s.count + (s.count === 1 ? " result" : " results") + " · " + k(s.seeds) + (s.seeds === 1 ? " seed" : " seeds");
}

/// The line under the search box once a search is done: how many were found, how many are
/// kept and shown, and which plugins sent nothing.
function summary(total, kept, shown, quiet) {
    let t = total + " found";
    if (kept < total)
        t += ", " + kept + " kept (repeats merged" + (kept >= 1000 ? ", best seeded first" : "") + ")";
    if (shown < kept)
        t += " · showing " + shown;
    if (quiet && quiet.length)
        t += " · nothing from " + quiet.join(", ");
    return t;
}

/// Where a result came from, for its row: "a.org", or "a.org and 2 more".
function sourceText(r) {
    const s = sourcesOf(r);
    return s.length > 1 ? s[0] + " and " + (s.length - 1) + " more" : (s[0] || "");
}

/// The torrent id in a result's magnet link (lower-case hex v1 hash), "" for other links.
function hashOf(url) {
    const m = /[?&]xt=urn:btih:([0-9a-fA-F]{40})(?:&|$)/.exec(String(url || ""));
    return m ? m[1].toLowerCase() : "";
}
