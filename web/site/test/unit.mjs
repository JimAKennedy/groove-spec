// SPDX-License-Identifier: Apache-2.0
// The parts of the site that need no browser. tools/check_guide.py runs it, and sets
// GROOVESPEC_MODULE to the module and GUIDE_SPECS to what tools/guide_specs.py prints.
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import { test } from "node:test";
import { pathToFileURL } from "node:url";

import { pageLink, refusedLicences } from "../build.mjs";
import { chapterOf } from "../chapters.mjs";
import { placeOf } from "../src/place.js";
import { Timeline } from "../src/timeline.js";

const { load } = await import(pathToFileURL(process.env.GROOVESPEC_MODULE));
const groovespec = await load();
const GUIDE = new URL("../../../docs/guide/", import.meta.url);
const chapters = readdirSync(GUIDE)
  .filter((name) => name.endsWith(".md"))
  .map((name) => {
    const markdown = readFileSync(new URL(name, GUIDE), "utf8");
    return { name: name.replace(".md", ""), markdown, ...chapterOf(markdown) };
  });

test("the page has the specs that the evaluators run", () => {
  const python = JSON.parse(process.env.GUIDE_SPECS);
  const here = chapters.flatMap(({ name, specs }) => specs.map((s) => ({ chapter: name, ...s })));
  assert.ok(here.length > 0);
  const inOrder = ({ chapter, name, kind, text }) => [chapter, name, kind, text];
  assert.deepEqual(here.map(inOrder), python.map(inOrder));
});

test("a chapter quotes the sentence that refuses its example", () => {
  for (const { name, markdown, specs } of chapters)
    for (const spec of specs.filter((s) => s.kind === "refused"))
      for (const { reason } of groovespec.perform(spec.text).refused)
        assert.ok(markdown.includes(`\`${reason}\``), `${name}, ${spec.name}: ${reason}`);
});

test("a chapter becomes a page", () => {
  const { title, html } = chapterOf(
    "---\nclass: gated\n---\n\n# A <b> title\n\nSo it is. <!-- [verified: A.B] -->\n\n" +
      '<!-- live: x -->\n```json\n{"a": "<"}\n```\n\n[there](../b.md)\n',
    (target) => `to:${target}`,
  );
  assert.equal(title, "A <b> title");
  assert.match(html, /<div class="spec" data-kind="live" data-name="x"><pre tabindex="0"><code>\{&quot;a&quot;: &quot;&lt;&quot;\}/);
  assert.match(html, /href="to:\.\.\/b\.md"/);
  assert.doesNotMatch(html, /verified|gated|<!--/);
});

test("links lead somewhere", () => {
  assert.equal(pageLink("01-a-first-rhythm.md#try-it"), "01-a-first-rhythm.html#try-it");
  assert.match(pageLink("../library.md"), /^https:\/\/github\.com\/.*\/blob\/main\/docs\/library\.md$/);
  assert.equal(pageLink("https://example.org/"), "https://example.org/");
  assert.throws(() => pageLink("../nowhere.md"), /there is nothing at/);
});

test("a licence that is not on the list is refused", () => {
  const lock = JSON.parse(readFileSync(new URL("../package-lock.json", import.meta.url)));
  assert.deepEqual(refusedLicences(lock), []);
  const packages = {
    "": {}, "node_modules/a": { license: "GPL-3.0" }, "node_modules/b": { license: "MIT" },
    "node_modules/c": { license: "MPL-2.0" }, "node_modules/d": { license: "MPL-2.0", dev: true },
    "node_modules/e": {},
  };
  assert.deepEqual(refusedLicences({ packages }), ["a: GPL-3.0", "c: MPL-2.0", "e: undefined"]);
});

const example = (path) => readFileSync(new URL(`../../../examples/${path}.json`, import.meta.url), "utf8");
const loop = (meter, pulse = "1/16") => `{"schemaVersion": 2, ${meter ? `"meter": ${meter},` : ""}
  "ensemble": {"lanes": {"kick": {"pulse": "${pulse}"}}},
  "statements": [{"play": {"lane": "kick", "pattern": {"euclid": [1, 1]}}}]}`;
const timelineOf = (text) => {
  const piece = groovespec.perform(text);
  assert.equal(piece.refused, null, JSON.stringify(piece.refused));
  return { piece, timeline: new Timeline(piece) };
};

test("the bars of a loop go on for ever", () => {
  const { timeline } = timelineOf(loop('"4/4"'));
  assert.equal(timeline.bars, Infinity);
  const { start, end, passage, beats, metered } = timeline.bar(5);
  assert.deepEqual([start, end, passage, metered], [5, 6, null, true]);
  assert.deepEqual(beats, [[5, 3], [5.25, 1], [5.5, 2], [5.75, 1]].map(([at, weight]) => ({ at, weight })));
  const seven = timelineOf(loop('{"groups": [2, 2, 3], "pulse": "1/8"}')).timeline.bar(1);
  assert.deepEqual([seven.start, seven.end], [0.875, 1.75]);
  assert.deepEqual(seven.beats.map(({ at }) => at), [0.875, 1.125, 1.375]);
  const none = timelineOf(loop(null)).timeline.bar(3);
  assert.deepEqual([none.start, none.end, none.beats, none.metered], [3, 4, [], false]);
});

test("the bars of each piece follow each other to its end", () => {
  for (const name of ["pieces/phasing", "pieces/club", "pieces/polymetric", "specs/toms-build"]) {
    const { piece, timeline } = timelineOf(example(name));
    let end = 0;
    const passages = new Set();
    for (let i = 0; i < timeline.bars; i++) {
      const bar = timeline.bar(i);
      assert.equal(bar.start, end, `${name}, bar ${i}`);
      assert.ok(bar.end > bar.start && bar.inEntry < bar.ofEntry);
      assert.equal(timeline.barAt(bar.start), i);
      assert.equal(timeline.barAt((bar.start + bar.end) / 2), i);
      passages.add(bar.passage);
      end = bar.end;
    }
    assert.equal(end, piece.length);
    assert.equal(timeline.barAt(end + 5), timeline.bars - 1);
    assert.deepEqual([...passages].sort(), Object.keys(piece.performance.passages).sort());
  }
});

test("an entry may end inside a bar, or have no meter", () => {
  const { timeline } = timelineOf(`{"schemaVersion": 2, "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
    "passages": {
      "a": {"meter": "3/4", "statements": [{"play": {"lane": "kick", "pattern": {"euclid": [1, 1]}}}]},
      "b": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [1, 2]}}}]}},
    "arrangement": [{"passage": "a", "pulses": 20, "of": "kick"}, {"passage": "b", "pulses": 24, "of": "kick"}]}`);
  const bars = Array.from({ length: timeline.bars }, (_, i) => timeline.bar(i));
  assert.deepEqual(bars.map(({ start, end, passage, inEntry }) => [start, end, passage, inEntry]), [
    [0, 0.75, "a", 0], [0.75, 1.25, "a", 1], [1.25, 2.25, "b", 0], [2.25, 2.75, "b", 1],
  ]);
  assert.deepEqual(bars[1].beats.map(({ at }) => at), [0.75, 1]);
});

test("a hit on a barline is in the bar that it begins", () => {
  // Thirds and fifths have no exact number in a computer.
  const { piece, timeline } = timelineOf(loop('{"groups": [2, 3], "pulse": "1/12"}', "1/12"));
  for (let i = 0; i < 3000; i++) {
    const { start, end } = timeline.bar(i);
    assert.deepEqual(piece.hitsBetween(start, end).map(({ pulse }) => pulse), [0, 1, 2, 3, 4].map((p) => 5 * i + p));
    assert.equal(timeline.barAt(start), i);
  }
});

test("a refusal is marked over the value it is about", () => {
  const marked = (text, line, column) => {
    const { from, to } = placeOf(text, line, column);
    return text.slice(from, to);
  };
  assert.equal(marked('{"a":\n  {"b": [1, "]"]}, "c": 2}', 2, 3), '{"b": [1, "]"]}');
  assert.equal(marked('["\u{1D11E}\\"x", 17, 5]', 1, 10), "17");
  assert.equal(marked('{"a": "b c", 5}', 1, 7), '"b c"');
  assert.equal(marked("[1,2\n", 2, 1), "2\n");
  assert.equal(marked('{"a": [1,\n2', 1, 7), "[1,");
  assert.equal(marked("[1 \u{1D11E}]", 1, 4), "\u{1D11E}");
  assert.equal(marked("", 1, 1), "");
  for (const { specs } of chapters)
    for (const { text, kind } of specs.filter((s) => s.kind === "refused")) {
      const [{ line, column }] = groovespec.perform(text).refused;
      assert.equal(marked(text, line, column), '{"euclid": [17, 16]}', kind);
    }
});
