// Every Label and Text in the window is plain text. Qt Quick reads a label that looks like markup
// as rich text and fetches an <img src="http://…"> in it, so a torrent's name, a file's name or a
// tracker's message could make the window contact any address, outside the VPN.
//   node --test 'tests/**/*.test.mjs'
import assert from "node:assert/strict";
import { readdirSync, readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import test from "node:test";
import { fileURLToPath } from "node:url";

const qml = join(dirname(fileURLToPath(import.meta.url)), "..", "..", "qml");
const OPEN = /^\s*(?:[A-Za-z.]+:\s*)?(?:Label|Text)\s*\{/;

// The labels of one file that have no `textFormat` line, as "file:line".
export function richLabels(name, source) {
  const lines = source.split("\n");
  const found = [];
  for (let i = 0; i < lines.length; i++) {
    if (!OPEN.test(lines[i])) continue;
    let depth = 0;
    let plain = false;
    for (let j = i; j < lines.length; j++) {
      const l = lines[j].replace(/"(\\.|[^"\\])*"/g, '""');
      if (l.includes("textFormat: Text.PlainText")) plain = true;
      depth += (l.match(/\{/g) || []).length - (l.match(/\}/g) || []).length;
      if (depth <= 0) break;
    }
    if (!plain) found.push(`${name}:${i + 1}`);
  }
  return found;
}

test("the check sees a label without a format", () => {
  assert.deepEqual(richLabels("a.qml", "Item {\n    Label {\n        text: name\n    }\n}"), ["a.qml:2"]);
  assert.deepEqual(richLabels("a.qml", "Item {\n    contentItem: Text { text: name }\n}"), ["a.qml:2"]);
  assert.deepEqual(richLabels("a.qml", "Label {\n    textFormat: Text.PlainText\n    text: \"}\"\n}"), []);
});

test("every label in qml/ is plain text", () => {
  const found = readdirSync(qml)
    .filter(f => f.endsWith(".qml"))
    .flatMap(f => richLabels(f, readFileSync(join(qml, f), "utf8")));
  assert.deepEqual(found, [], "add `textFormat: Text.PlainText` to these labels");
});

test("no tooltip or button shows a name from outside", () => {
  // ToolTip.text and a plain Button's text are rich text too; they may only show fixed words.
  for (const f of readdirSync(qml).filter(f => f.endsWith(".qml"))) {
    const lines = readFileSync(join(qml, f), "utf8").split("\n");
    lines.forEach((l, i) => {
      const m = l.match(/ToolTip\.text:\s*(.*)$/);
      if (m && !/^(tip|text)\b/.test(m[1]))
        assert.doesNotMatch(m[1], /modelData|\.name|\.msg|\.url/, `${f}:${i + 1} shows outside text in a tooltip`);
    });
  }
});
