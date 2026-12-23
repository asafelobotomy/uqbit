.pragma library
// Pure helpers for the add sheet's content picker: a torrent's files as a folder tree, which of
// them are picked and at what priority. No Qt calls, so tests/gui/filetree.test.mjs runs them
// with Node.
//
// files: [{path: "Folder/sub/file.mkv", size, index}] (index = the file's place in the torrent);
// prios: one number per file, by index: 0 skip, 1 normal, 6 high, 7 maximum.

/// The priorities the picker offers, in order.
var priorities = [
    { value: 0, label: "Skip" },
    { value: 1, label: "Normal" },
    { value: 6, label: "High" },
    { value: 7, label: "Maximum" }
];

function prioLabel(v) {
    const p = priorities.find(x => x.value === v);
    return p ? p.label : "Mixed";
}

function prioOf(prios, i) {
    const v = prios && i < prios.length ? Number(prios[i]) : 1;
    return isNaN(v) ? 1 : v;
}

/// How many files and bytes there are, and how many of them are picked.
function summary(files, prios) {
    let size = 0, chosen = 0, chosenSize = 0;
    for (const f of files || []) {
        const s = Math.max(0, Number(f.size) || 0);
        size += s;
        if (prioOf(prios, f.index) > 0) {
            ++chosen;
            chosenSize += s;
        }
    }
    return { count: (files || []).length, chosen: chosen, size: size, chosenSize: chosenSize };
}

/// The folder tree: {name, path, dir, size, files: [indexes], children: [...]}.
function tree(files) {
    const root = { name: "", path: "", dir: true, size: 0, files: [], children: [], byName: {} };
    for (const f of files || []) {
        const parts = String(f.path || "").split("/").filter(p => p !== "");
        let node = root;
        const size = Math.max(0, Number(f.size) || 0);
        node.size += size;
        node.files.push(f.index);
        for (let i = 0; i < parts.length - 1; ++i) {
            const path = parts.slice(0, i + 1).join("/");
            let next = node.byName[parts[i]];
            if (!next) {
                next = { name: parts[i], path: path, dir: true, size: 0, files: [], children: [], byName: {} };
                node.byName[parts[i]] = next;
                node.children.push(next);
            }
            node = next;
            node.size += size;
            node.files.push(f.index);
        }
        node.children.push({ name: parts.length ? parts[parts.length - 1] : String(f.path || ""),
                             path: String(f.path || ""), dir: false, size: size, files: [f.index], children: [] });
    }
    return root;
}

function stateOf(files, prios) {
    let on = 0;
    for (const i of files)
        if (prioOf(prios, i) > 0)
            ++on;
    return on === 0 ? 0 : on === files.length ? 2 : 1;
}

function prioOfAll(files, prios) {
    let p = null;
    for (const i of files) {
        const v = prioOf(prios, i);
        if (v === 0)
            continue;
        if (p === null)
            p = v;
        else if (p !== v)
            return -1;
    }
    return p === null ? 0 : p;
}

function chosenSize(node, filesByIndex, prios) {
    let s = 0;
    for (const i of node.files)
        if (prioOf(prios, i) > 0)
            s += Math.max(0, Number((filesByIndex[i] || {}).size) || 0);
    return s;
}

/// Whether a folder is open: what was asked (`open`, by path), else open when it is the
/// torrent's own folder or the torrent is small.
function isOpen(node, depth, open, small) {
    if (open && Object.prototype.hasOwnProperty.call(open, node.path))
        return !!open[node.path];
    return small || depth === 0;
}

/// The rows to show: folders (open or closed) and files, each {key, name, depth, dir, open,
/// size, chosenSize, state: 0 none / 1 some / 2 all, prio (-1 mixed), files: [indexes]}.
/// With `filter`, only the files whose path has it, flat. `bySize`: the largest first.
function rows(files, prios, open, filter, bySize) {
    const list = files || [];
    const byIndex = {};
    for (const f of list)
        byIndex[f.index] = f;
    const out = [];
    const row = (node, depth, isDir, opened) => ({
        key: (isDir ? "d:" : "f:") + node.path, name: node.name, path: node.path, depth: depth,
        dir: isDir, open: opened, size: node.size, chosenSize: chosenSize(node, byIndex, prios),
        state: stateOf(node.files, prios), prio: prioOfAll(node.files, prios), files: node.files
    });
    const needle = String(filter || "").trim().toLowerCase();
    if (needle !== "") {
        for (const f of list)
            if (String(f.path).toLowerCase().indexOf(needle) >= 0)
                out.push(row({ name: f.path, path: f.path, size: Math.max(0, Number(f.size) || 0), files: [f.index] }, 0, false, false));
        if (bySize)
            out.sort((a, b) => b.size - a.size);
        return out;
    }
    const small = list.length <= 40;
    const walk = (node, depth) => {
        const kids = node.children.slice().sort((a, b) => (b.dir - a.dir) || (bySize ? b.size - a.size : 0) || a.name.localeCompare(b.name));
        for (const k of kids) {
            if (!k.dir) {
                out.push(row(k, depth, false, false));
                continue;
            }
            const opened = isOpen(k, depth, open, small);
            out.push(row(k, depth, true, opened));
            if (opened)
                walk(k, depth + 1);
        }
    };
    walk(tree(list), 0);
    return out;
}

/// The kinds of file the picker can tick or untick together, by the end of the name.
var kinds = [
    { id: "video", label: "Video", ext: "mkv mp4 avi mov wmv m4v webm ts m2ts mpg mpeg flv vob" },
    { id: "audio", label: "Audio", ext: "mp3 flac ogg opus m4a aac wav wma ape alac mka" },
    { id: "subs", label: "Subtitles", ext: "srt ass ssa sub idx vtt sup" },
    { id: "picture", label: "Pictures", ext: "jpg jpeg png gif webp bmp tif tiff svg" },
    { id: "text", label: "Documents", ext: "txt nfo pdf epub mobi azw3 doc docx md cbz cbr djvu" },
    { id: "archive", label: "Archives", ext: "zip rar 7z tar gz xz bz2 zst iso" },
    { id: "other", label: "Other", ext: "" }
];

function kindOf(path) {
    const name = String(path || "").split("/").pop().toLowerCase();
    const dot = name.lastIndexOf(".");
    const ext = dot > 0 ? name.slice(dot + 1) : "";
    for (const k of kinds)
        if (ext !== "" && (" " + k.ext + " ").indexOf(" " + ext + " ") >= 0)
            return k.id;
    return "other";
}

/// The kinds a torrent holds, in the order above: {id, label, count, size, state (0 none,
/// 1 some, 2 all picked), files: [indexes]}.
function kindList(files, prios) {
    const by = {};
    for (const f of files || []) {
        const id = kindOf(f.path);
        const k = by[id] || (by[id] = { count: 0, size: 0, files: [] });
        ++k.count;
        k.size += Math.max(0, Number(f.size) || 0);
        k.files.push(f.index);
    }
    return kinds.filter(k => by[k.id]).map(k => ({ id: k.id, label: k.label, count: by[k.id].count, size: by[k.id].size,
                                                    state: stateOf(by[k.id].files, prios), files: by[k.id].files }));
}

/// A folder kept for later: the newest first, no repeats, eight at most.
function rememberFolder(list, folder) {
    const f = String(folder || "").trim();
    if (f === "")
        return list || [];
    return [f].concat((list || []).filter(x => x !== f)).slice(0, 8);
}

/// What a priority picked for some files does to all of them: the new list.
function setPriority(prios, files, value) {
    const out = (prios || []).slice();
    for (const i of files)
        if (i >= 0 && i < out.length)
            out[i] = value;
    return out;
}

/// The sheet's line about the swarm: "1,234 seeds · 56 leeches, as limetorrents lists them".
function swarmLine(item) {
    const s = Number(item.seeds), l = Number(item.leechers);
    if (!(s >= 0) && !(l >= 0))
        return "";
    const n = v => v >= 0 ? Math.round(v).toLocaleString("en-US") : "?";
    return n(s) + (s === 1 ? " seed" : " seeds") + " · " + n(l) + (l === 1 ? " leech" : " leeches")
        + (item.source ? ", as " + item.source + " lists them" : "");
}

/// What the sheet says about where an item's files are coming from.
function metaLine(item, now) {
    if (!item.ok)
        return item.error || "";
    if (item.meta === "fetching") {
        const waited = item.since ? Math.max(0, Math.round(now - item.since)) : 0;
        const what = item.kind === "url" ? "Getting the torrent" : "Asking peers for its file list";
        return waited >= 30 ? what + "… no answer yet (" + waited + " s). You can add it now and pick files once it's in your list."
                            : what + "…";
    }
    if (item.meta === "failed")
        return item.meta_error ? "Its files will show once it's added (" + item.meta_error + ")" : "Its files will show once it's added";
    return "";
}
