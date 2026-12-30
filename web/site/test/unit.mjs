// SPDX-License-Identifier: Apache-2.0
// The parts of the site that need no browser. tools/check_guide.py runs it, and sets
// GROOVESPEC_MODULE to the module and GUIDE_SPECS to what tools/guide_specs.py prints.
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import { test } from "node:test";
import { pathToFileURL } from "node:url";

import { describes, noticesOf, pageLink, refusedLicences } from "../build.mjs";
import { withPolicy } from "../policy.mjs";
import { chapterOf } from "../chapters.mjs";
import { Clock } from "../src/clock.js";
import { DRUMS, VOICES, drumOf, loudnessOf, soundOf, soundsOf, speedOf, voicesOf } from "../src/drums.js";
import { difference } from "../src/same.js";
import { labelsOf } from "../src/labels.js";
import { asFraction } from "../src/fraction.js";
import { frequencyOf, pluck } from "../src/notes.js";
import { placeOf } from "../src/place.js";
import { Timeline } from "../src/timeline.js";
import { verdict } from "../src/verdict.js";

const { load } = await import(pathToFileURL(process.env.GROOVESPEC_MODULE));
const groovespec = await load();
const GUIDE = new URL("../../../docs/guide/", import.meta.url);
const chapters = readdirSync(GUIDE)
  .filter((name) => name.endsWith(".md"))
  .map((name) => {
    const markdown = readFileSync(new URL(name, GUIDE), "utf8");
    return { name: name.replace(".md", ""), markdown, ...chapterOf(markdown) };
  });

const refusals = chapterOf(readFileSync(new URL("../reference/refusals.md", GUIDE), "utf8"));

test("the page has the specs that the evaluators run", () => {
  const python = JSON.parse(process.env.GUIDE_SPECS);
  const here = [...chapters, { name: "refusals", ...refusals }].flatMap(({ name, specs }) => specs.map((s) => ({ chapter: name, ...s })));
  assert.ok(here.length > 0);
  const inOrder = ({ chapter, name, kind, text, tempo }) => [chapter, name, kind, text, tempo ?? null];
  assert.deepEqual(here.map(inOrder), python.map(inOrder));
});

test("a chapter quotes the sentence that refuses its example", () => {
  for (const { name, markdown, specs } of chapters)
    for (const spec of specs.filter((s) => s.kind === "refused"))
      for (const { reason } of groovespec.perform(spec.text).refused)
        assert.ok(markdown.includes(`\`${reason}\``), `${name}, ${spec.name}: ${reason}`);
});

test("a drum chapter shows nothing of a later path, not even to refuse it", () => {
  const drums = chapters.filter(({ path }) => path.name === "Drums");
  assert.ok(drums.length >= 8);
  for (const { name, specs } of drums)
    for (const spec of specs.filter((s) => s.kind === "refused"))
      for (const { kind, reason } of groovespec.perform(spec.text).refused)
        assert.ok(kind !== "unsupported" && !reason.startsWith("key not allowed") && !reason.includes("needs schemaVersion"), `${name}, ${spec.name}: ${reason}`);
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

test("a marker can say the tempo that a box opens with, and that a spec is a whole piece", () => {
  const { specs, html } = chapterOf('# A\n\n<!-- live: x tempo 112 piece phasing -->\n```json\n{}\n```\n\n<!-- live: y refused tempo 90 -->\n```json\n{}\n```\n');
  assert.deepEqual(specs.map(({ name, kind, tempo }) => [name, kind, tempo]), [["x", "live", 112], ["y", "refused", 90]]);
  assert.match(html, /data-kind="live" data-name="x" data-tempo="112">/);
  assert.doesNotMatch(html, /phasing/);
});

test("what a path says of itself can lead to another chapter", () => {
  const { path } = chapterOf("# T\n\n**Path: On.** Go back to [chapter 1](01-x.md), & read.\n", (target) => `to:${target}`);
  assert.deepEqual(path, { name: "On", html: 'Go back to <a href="to:01-x.md">chapter 1</a>, &amp; read.' });
});

test("a marker can say which spec of another chapter it builds on", () => {
  const { specs } = chapterOf("# T\n\n<!-- live: a tempo 90 builds on 01-x/b-c -->\n```json\n{}\n```\n");
  assert.deepEqual(specs, [{ name: "a", kind: "live", tempo: 90, text: "{}\n" }]);
});

test("a comment at the start of a line of text is refused, because Markdown reads the line as HTML", () => {
  assert.throws(() => chapterOf("# A\n\nIt is.\n<!-- [verified: A.B] --> So `x` is.\n"), /starts a line of text/);
  assert.doesNotMatch(chapterOf("# A\n\n<!-- runs: a -->\n```console\n$ a\n```\n").html, /<!--/);
  for (const { html } of chapters) assert.doesNotMatch(html, /<!--|verified/);
});

test("the settings that a chapter gives for an editor do what it says", async () => {
  const { markdown } = chapters.find(({ name }) => name === "08-is-it-right");
  const settings = JSON.parse(markdown.match(/```json\n(\{"json\.schemas"[^]*?)```/)[1]);
  const [{ fileMatch, url }] = settings["json.schemas"];
  const { default: json } = await import("vscode-json-languageservice"); // which VS Code uses
  const inTheRepository = url.replace("https://raw.githubusercontent.com/JimAKennedy/groove-spec/main/", "../../../");
  const schema = JSON.parse(readFileSync(new URL(inTheRepository, import.meta.url), "utf8"));
  const service = json.getLanguageService({});
  service.configure({ validate: true, schemas: [{ uri: url, fileMatch, schema }] });
  const open = (text) => {
    const document = json.TextDocument.create("file:///my.groove.json", "json", 1, text);
    return [document, service.parseJSONDocument(document)];
  };
  const offered = async (text) => {
    const [document, parsed] = open(text.replace("|", ""));
    const { items } = await service.doComplete(document, document.positionAt(text.indexOf("|")), parsed);
    return items.map(({ label }) => label.replaceAll('"', ""));
  };
  const types = await offered('{"schemaVersion": 3, "statements": [{"process": {"type": |}}]}');
  for (const type of ["break", "construction", "reduction", "phase-shift-lock", "transition"]) assert.ok(types.includes(type), type);
  const patterns = await offered('{"schemaVersion": 3, "statements": [{"play": {"lane": "x", "pattern": {|}}}]}');
  for (const each of ["euclid", "rotate", "union"]) assert.ok(patterns.includes(each), each);
  const wrongIn = (text) => service.doValidation(...open(text));
  assert.ok((await wrongIn(example("specs/toms-build").replace('"statements"', '"statement"'))).length > 0);
  assert.deepEqual(await wrongIn(example("specs/toms-wrong")), []);
  assert.ok(groovespec.perform(example("specs/toms-wrong")).refused);
});

test("a page says which release it describes", () => {
  assert.deepEqual(describes("v3.0.0-0-g1a2b3c4\n"), { says: "v3.0.0", commit: "1a2b3c4" });
  assert.deepEqual(describes("v3.0.0-12-g1a2b3c4"), { says: "v3.0.0 and later changes", commit: "1a2b3c4" });
  for (const not of ["", "1a2b3c4", "nightly-2-g1a2b3c4"]) assert.throws(() => describes(not), /cannot tell a release/);
});

test("a page may run only the scripts that are named", () => {
  const page = (script) => `<!DOCTYPE html><html><head></head><body>${script}</body></html>`;
  assert.match(withPolicy(page('<script type="module" src="/x.js"></script>')), /<head><meta http-equiv="Content-Security-Policy" content="default-src 'none'; /);
  for (const script of ["<script>alert(1)</script>", '<script type="module">alert(1)</script>', "<script\naria-hidden=\"true\">alert(1)</script >"])
    assert.throws(() => withPolicy(page(script)), /a script that policy\.mjs does not name/);
  assert.throws(() => withPolicy(page('<a onclick="alert(1)">x</a>')), /onclick/);
  assert.throws(() => withPolicy("<p>no head</p>"), /no head/);
});

test("two parts of a page with one name have an address each", () => {
  const { html } = chapterOf("# A\n\n## `x.h`\n\n### `reduce`\n\n## y\n\n### `reduce`\n\n### `reduce`\n");
  assert.deepEqual([...html.matchAll(/<(h\d) id="([^"]+)"/g)].map(([, tag, id]) => [tag, id]),
    [["h2", "x-h"], ["h3", "reduce"], ["h2", "y"], ["h3", "reduce-1"], ["h3", "reduce-2"]]);
});

test("links lead somewhere", () => {
  assert.equal(pageLink("01-a-first-rhythm.md#try-it"), "01-a-first-rhythm.html#try-it");
  assert.equal(pageLink("../references.md#ref-besada-2021"), "references.html#ref-besada-2021");
  assert.equal(pageLink("../reference/refusals.md#malformed"), "refusals.html#malformed");
  assert.match(pageLink("../library.md"), /^https:\/\/github\.com\/.*\/blob\/main\/docs\/library\.md$/);
  assert.match(pageLink("../../examples/specs"), /\/tree\/main\/examples\/specs$/);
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
    "node_modules/font": { license: "OFL-1.1" }, "node_modules/f": { license: "BlueOak-1.0.0" },
    "node_modules/g": { license: "BlueOak-1.0.0", dev: true }, "node_modules/h": { license: "CC0-1.0", dev: true },
    // sharp is let through by its name, and only to build with.
    "node_modules/@img/sharp-x": { license: "LGPL-3.0-or-later", dev: true },
    "node_modules/z/node_modules/@img/sharp-y": { license: "Apache-2.0 AND LGPL-3.0-or-later", dev: true },
    "node_modules/@img/sharp-z": { license: "LGPL-3.0-or-later" }, "node_modules/i": { license: "LGPL-3.0-or-later", dev: true },
    "node_modules/@img/sharp-w": { license: "GPL-3.0", dev: true },
  };
  assert.deepEqual(refusedLicences({ packages }), ["a: GPL-3.0", "c: MPL-2.0", "e: undefined", "f: BlueOak-1.0.0",
    "@img/sharp-z: LGPL-3.0-or-later", "i: LGPL-3.0-or-later", "@img/sharp-w: GPL-3.0"]);
});

test("the notices have the licence of every package named", () => {
  const lock = JSON.parse(readFileSync(new URL("../package-lock.json", import.meta.url)));
  const text = noticesOf(["@fontsource-variable/inter", "@codemirror/view"], lock);
  assert.match(text, /@fontsource-variable\/inter [\d.]+ \(OFL-1\.1\)\n\n[^]*SIL OPEN FONT LICENSE/);
  assert.match(text, /@codemirror\/view [\d.]+ \(MIT\)\n\nMIT License/);
  assert.throws(() => noticesOf(["nothing"], lock), /nothing/);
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
  for (const { name, specs } of chapters)
    for (const { text } of specs.filter((s) => s.kind === "refused"))
      for (const { line, column } of groovespec.perform(text).refused)
        assert.doesNotThrow(() => JSON.parse(marked(text, line, column)), name); // one whole value
});

test("the clock keeps its place through changes of tempo", () => {
  const clock = new Clock(10, 4, 120); // a whole note is 2 seconds
  assert.equal(clock.when(5), 12);
  assert.equal(clock.at(11), 4.5);
  assert.equal(clock.at(1), 4);
  clock.change(5, 60); // from second 12, 4 seconds
  assert.deepEqual([clock.when(4.5), clock.when(5), clock.when(6)], [11, 12, 16]);
  assert.deepEqual([clock.at(11), clock.at(14)], [4.5, 5.5]);
  clock.hold(6, 20);
  assert.deepEqual([clock.when(6), clock.when(7), clock.at(22)], [20, 24, 6.5]);
  for (let i = 0; i < 50; i++) clock.change(7 + i / 8, 100 + i);
  assert.ok(Math.abs(clock.at(clock.when(20)) - 20) < 1e-9);
});

test("the drums are those of the example engine", () => {
  const source = readFileSync(new URL("../../../examples/midi-engine/main.cpp", import.meta.url), "utf8");
  const table = source.match(/kDrums\[\] = \{([^]*?)\};/)[1];
  assert.deepEqual([...table.matchAll(/\{"(\w+)", (\d+)\}/g)].map(([, word, n]) => [word, Number(n)]), DRUMS);
  for (const [, stratum, n] of source.matchAll(/stratum == "(\w+)"\) return (\d+);/g))
    assert.equal(drumOf("x", stratum), Number(n));
  assert.equal(drumOf("Open-Hat"), 46);
  assert.equal(drumOf("x"), 76);
});

test("the drums of the voices are those of the example engine", () => {
  const source = readFileSync(new URL("../../../examples/midi-engine/main.cpp", import.meta.url), "utf8");
  const table = source.match(/kVoices = \{([^]*?)\};/)[1];
  assert.deepEqual([...table.matchAll(/\{\{(\d+), "(\w+)"\}, (\d+)\}/g)].map(([, lane, voice, n]) => [Number(lane), voice, Number(n)]), VOICES);
});

test("no two voices of a lane sound alike", () => {
  assert.deepEqual(soundsOf("hat", undefined, ["closed", "pedal", "open"]),
    { closed: { drum: 42, speed: 1 }, pedal: { drum: 44, speed: 1 }, open: { drum: 46, speed: 1 } });
  // The first that has no drum of its own is the lane's, as in the example engine.
  assert.deepEqual(soundsOf("snare", undefined, ["full", "rim"]).full, { drum: 38, speed: 1 });
  // One that is named before the drum of the lane is below it, and one after is above.
  const { floor, low, top } = soundsOf("toms", undefined, ["floor", "low", "mid", "high", "top"]);
  assert.ok(floor.drum === low.drum && floor.speed < low.speed && top.speed > low.speed);
  for (const voices of [["full", "rim", "ghost"], ["shut", "closed", "open"], ["a", "b", "low", "c"]])
    for (const lane of ["hat", "snare", "toms", "x"]) {
      const sounds = Object.values(soundsOf(lane, undefined, voices)).map(({ drum, speed }) => `${drum} ${speed}`);
      assert.equal(new Set(sounds).size, voices.length, `${lane}: ${sounds}`);
    }
});

test("a step changes how fast a drum is played", () => {
  assert.deepEqual([0, 12, -12].map((step) => speedOf("1/12", step)), [1, 2, 0.5]);
  assert.equal(speedOf("1/24", 24), 2);
});

test("the voices of a spec are read from its text", () => {
  assert.deepEqual(voicesOf(example("specs/voices")), { hat: ["closed", "open"], toms: ["low", "high"] });
  assert.deepEqual(voicesOf(example("specs/tuned")), {});
});

test("every drum makes a sound that dies away", () => {
  for (const drum of new Set([...DRUMS.map(([, n]) => n), ...VOICES.map(([, , n]) => n), 76])) {
    const samples = soundOf(drum, 48000);
    const loudest = (from, to) => samples.slice(from, to).reduce((m, x) => Math.max(m, Math.abs(x)), 0);
    assert.ok(loudest(0) > 0.1 && loudest(0) <= 1.01, `${drum}: ${loudest(0)}`);
    assert.ok(loudest(-50) < 0.08 * loudest(0), `${drum} ends with a click`);
  }
  const levels = [1, 2, 3, 9, 0].map((level) => loudnessOf(level));
  assert.deepEqual(levels, [...levels].sort((a, b) => b - a));
});

test("a louder mark is louder, and so is an accent on it", () => {
  const marks = ["ppp", "pp", "p", "mp", "mf", "f", "ff", "fff"];
  const plain = marks.map((mark) => loudnessOf(0, mark));
  assert.deepEqual(plain, [...new Set(plain)].sort((a, b) => a - b));
  assert.equal(loudnessOf(0, "mf"), loudnessOf(0));
  for (const mark of marks) {
    const levels = [1, 2, 3, 9].map((level) => loudnessOf(level, mark));
    assert.deepEqual(levels, [...levels].sort((a, b) => b - a), mark);
    assert.ok(levels.at(-1) > loudnessOf(0, mark) && levels[0] <= 1.25, mark);
  }
});

test("a note has the pitch that its origin, unit and step give it", () => {
  const near = (a, b) => assert.ok(Math.abs(a - b) < 1e-9 * b, `${a}, ${b}`);
  near(frequencyOf("A4", "1/12", 0), 440);
  near(frequencyOf("C4", "1/12", 9), 440); // middle C is C4, as in midi-engine
  near(frequencyOf("C3", "1/24", 24), 2 * frequencyOf("C3", "1/12", 0));
  near(frequencyOf("Bb3", "1/12", 0), frequencyOf("A#3", "1/12", 0));
  near(frequencyOf("Cb4", "1/12", 0), frequencyOf("B3", "1/12", 0));
  near(frequencyOf("C-1", "1/12", 69), 440);
  const samples = pluck(8000);
  assert.ok(samples.every((x) => Math.abs(x) <= 1) && Math.abs(samples.at(-1)) < 0.01);
});

const pieceOf = (text) => timelineOf(text).piece;
/** A loop, version 3, in 4/4. `lanes` is { name: [pulse, pattern, accent] }. */
const grooveOf = (lanes, ...processes) => pieceOf(JSON.stringify({
  schemaVersion: 3, meter: "4/4",
  ensemble: { lanes: Object.fromEntries(Object.entries(lanes).map(([name, [pulse]]) => [name, { pulse }])) },
  statements: [
    ...Object.entries(lanes).map(([lane, [, pattern, accent]]) => ({ play: { lane, pattern, ...(accent && { accent }) } })),
    ...processes.map((process) => ({ process })),
  ],
}));

test("what sounds the same is the same, however it is written", () => {
  const four = grooveOf({ kick: ["1/16", { euclid: [4, 16] }] });
  assert.equal(difference(four, grooveOf({ kick: ["1/4", { euclid: [1, 1] }] })), null);
  assert.equal(difference(four, grooveOf({ kick: ["1/16", { residue: [4, [0]] }], hat: ["1/8", { euclid: [0, 4] }] })), null);
  const third = { kick: ["1/12", { euclid: [1, 3] }] };
  assert.equal(difference(grooveOf(third), four), null);

  const [low, high] = [{ residue: [16, [0]] }, { residue: [16, [8]] }];
  const accented = (accent) => grooveOf({ kick: ["1/16", { euclid: [4, 16] }, accent] });
  assert.deepEqual(difference(four, accented(low)), { lane: "kick", at: 0, what: "accent" });
  assert.deepEqual(difference(accented([low, high]), accented([high, low])), { lane: "kick", at: 0, what: "accent" });
  assert.equal(difference(accented(low), accented({ meter: "bar" })), null);
  assert.deepEqual(difference(four, grooveOf({ kick: ["1/16", { fixed: [0, 4, 8, 13], steps: 16 }] })),
    { lane: "kick", at: 0.75, what: "hit" });
  assert.deepEqual(difference(four, grooveOf({ snare: ["1/16", { euclid: [4, 16] }] })).at, 0);
});

test("a label is the shortest that tells a voice from the others", () => {
  const labels = (...names) => names.map((name) => labelsOf(names)[name]);
  assert.deepEqual(labels("closed", "pedal", "open"), ["c", "p", "o"]);
  assert.deepEqual(labels("low", "low_mid", "hi_mid", "high"), ["l", "lm", "hm", "h"]);
  assert.deepEqual(labels("low", "mute", "mid"), ["l", "mu", "mi"]);
  assert.deepEqual(labels("a", "ab"), ["a", "ab"]);
  assert.deepEqual(labels("only"), ["o"]);
});

test("a voice or a step makes two pieces differ, and naming voices alone does not", () => {
  const toms = (extra, ...statements) => JSON.stringify({
    schemaVersion: 4, meter: "4/4",
    ensemble: { lanes: { toms: { pulse: "1/16", ...extra } } },
    statements: [{ play: { lane: "toms", pattern: { euclid: [4, 16] } } }, ...statements],
  });
  const told = (mine, its) => {
    const { piece, timeline } = timelineOf(mine);
    return verdict(piece, pieceOf(its), timeline, [mine, its].map(voicesOf));
  };
  const voices = { voices: ["low", "high"] };
  const cycle = (...items) => ({ voice: { lane: "toms", cycle: items } });
  const steps = { pitch: { unit: "1/12 octave", range: [-5, 5] } };
  const tuned = (...items) => ({ pitch: { lane: "toms", cycle: items } });
  assert.ok(told(toms(voices), toms({})).right);
  assert.ok(told(toms(voices), toms(voices, cycle("low"))).right);
  assert.ok(told(toms(steps), toms(steps, tuned(0))).right);
  assert.equal(told(toms(voices), toms(voices, cycle("low", "high"))).says, "Not yet. In bar 1, the sounds of toms are different.");
  assert.equal(told(toms(voices, cycle("low", "low", "low", "low", "high")), toms(voices)).says, "Not yet. In bar 2, the sounds of toms are different.");
  assert.equal(told(toms(steps, tuned(0, 3)), toms(steps)).says, "Not yet. In bar 1, the tuning of toms is different.");
});

test("an exercise compares notes by their pitch, their length and their dynamic", () => {
  const cello = (extra, ...statements) => JSON.stringify({
    schemaVersion: 6, meter: "4/4", ensemble: { lanes: { cello: { pulse: "1/8", ...extra } } },
    statements: [{ play: { lane: "cello", pattern: { euclid: [4, 8] } } }, ...statements],
  });
  const at = (origin, unit) => ({ pitch: { ...(origin && { origin }), unit, range: [-24, 24] } });
  const steps = (...cycle) => ({ pitch: { lane: "cello", cycle } });
  const told = (mine, its) => {
    const { piece, timeline } = timelineOf(mine);
    return verdict(piece, pieceOf(its), timeline).says;
  };
  const right = "Right. It sounds just like the answer.";
  const not = (what) => `Not yet. In bar 1, the ${what} of cello are different.`;
  const tuning = "Not yet. In bar 1, the tuning of cello is different.";
  const own = cello(at("C3", "1/12 octave"), steps(0, 3));
  assert.equal(told(own, own), right);
  assert.equal(told(cello(at("C3", "1/24 octave"), steps(0, 6)), own), right); // the same notes in smaller steps
  assert.equal(told(cello(at("C3", "1/24 octave"), steps(0, 3)), own), tuning);
  assert.equal(told(cello(at("D3", "1/12 octave"), steps(0, 3)), own), tuning);
  assert.equal(told(cello(at(null, "1/12 octave"), steps(0, 3)), own), tuning);
  const lengths = { lengths: ["1/8", "1/4"] };
  assert.equal(told(cello(lengths, { length: { lane: "cello", cycle: ["1/8", "1/4"] } }), cello(lengths)), not("lengths"));
  const dynamics = { dynamics: ["mf", "p"] };
  assert.equal(told(cello(dynamics, { dynamic: { lane: "cello", cycle: ["mf", "p"] } }), cello(dynamics)), not("dynamics"));
});

test("a length is written as the fraction that it is", () => {
  assert.deepEqual([1, 0.25, 3 / 16, 1 / 3, 5 / 2, 7 / 48].map(asFraction), ["1/1", "1/4", "3/16", "1/3", "5/2", "7/48"]);
});

test("a loop is compared until all of it has come round", () => {
  const toms = { toms: ["1/16", { euclid: [4, 16] }] };
  const build = (to) => grooveOf(toms, { type: "construction", lane: "toms", span: [0, to] });
  assert.equal(difference(build(8), build(8)), null);
  assert.ok(difference(build(8), build(9)).at > 0);
  const breakAt = (every) => ({ type: "break", lanes: ["toms"], every: { bars: every }, length: { bars: 1 } });
  assert.deepEqual(difference(grooveOf(toms, breakAt(64)), grooveOf(toms)), { lane: "toms", at: 63, what: "hit" });
  const shift = (from) => ({ type: "phase-shift-lock", lane: "toms", span: [from, from + 1], offset: 1 });
  assert.equal(difference(grooveOf(toms, shift(40)), grooveOf(toms)).at, 41);
  // Two that part only where long patterns meet: 13 against 16, in the last bar of the round.
  const long = (last) => grooveOf({ a: ["1/16", { euclid: [1, 13] }], b: ["1/16", { fixed: [last], steps: 208 }] });
  assert.equal(difference(long(207), long(206)).at, 206 / 16);
  assert.deepEqual(Object.keys(difference(
    grooveOf({ a: ["1/16", { euclid: [1, 9973] }], b: ["1/16", { euclid: [1, 9967] }] }),
    grooveOf({ a: ["1/16", { euclid: [1, 9973] }], b: ["1/16", { euclid: [1, 9967] }] }))), ["unsure"]);
});

test("the chapter's two playings are the same with repeat, and differ with redraw", () => {
  const { specs } = chapters.find(({ name }) => name === "17-repeat-or-redraw");
  const playings = (which) => {
    const piece = pieceOf(specs.find(({ name }) => name === which).text);
    return [0, 1].map((bar) => piece.hitsBetween(bar, bar + 1).map(({ lane, pulse }) => `${lane} ${pulse}`));
  };
  const [first, second] = playings("same-twice");
  const [again, anew] = playings("new-each-time");
  assert.deepEqual(second, first);
  assert.deepEqual(again, first);
  assert.notDeepEqual(anew, again);
});

test("a loop is compared past the last change that it makes", () => {
  const loop = (play, law) => pieceOf(JSON.stringify({
    schemaVersion: 7, seed: 7, meter: "4/4", ensemble: { lanes: { bell: { pulse: "1/4" } } },
    statements: [{ play: { lane: "bell", pattern: { euclid: [1, 4] }, ...play } }, ...(law ? [{ law: { lane: "bell", ...law } }] : [])],
  }));
  const turned = loop({ then: [{ at: 100, pattern: { residue: [7, [3]] } }] });
  assert.ok(difference(turned, loop({})).at >= 100);
  assert.equal(difference(turned, turned), null);
  // A stretch has a period of its own, so the round takes it in.
  const long = (last) => loop({ then: [{ at: 100, pattern: { fixed: [0, ...(last ? [60] : [])], steps: 61 } }] });
  assert.ok(difference(long(true), long(false)).at >= 100);
  const still = loop({}, { keep: "1/1" });
  assert.equal(difference(still, loop({}, { keep: "1/1", to: "1/1", span: [100, 200] })), null);
  assert.ok(difference(still, loop({}, { keep: "1/1", to: "0/1", span: [100, 200] })).at >= 100);
});

test("a loop with chance in it is compared for long enough", () => {
  const drawn = (seed, keep) => pieceOf(JSON.stringify({
    schemaVersion: 5, seed, meter: "4/4", ensemble: { lanes: { bell: { pulse: "1/4" } } },
    statements: [{ play: { lane: "bell", pattern: { euclid: [1, 4] } } }, { law: { lane: "bell", keep } }],
  }));
  assert.equal(difference(drawn(7, "1/2"), drawn(7, "1/2")), null);
  // Of the seeds, one whose draws agree at both chances for eight bars and then do not.
  const late = Array.from({ length: 400 }, (_, seed) => difference(drawn(seed, "9/10"), drawn(seed, "1/1"))?.at).filter((at) => at >= 8);
  const never = Array.from({ length: 400 }, (_, seed) => difference(drawn(seed, "9/10"), drawn(seed, "1/1"))).filter((d) => d === null);
  assert.ok(late.length > 50 && never.length < 5, `${late.length}, ${never.length}`);
});

test("pieces are compared to their ends", () => {
  const toms = example("specs/toms-build");
  assert.equal(difference(pieceOf(toms), pieceOf(toms)), null);
  const shorter = toms.replace(/("passage": "B", "bars": )4/, "$13");
  assert.notEqual(shorter, toms);
  assert.deepEqual(difference(pieceOf(toms), pieceOf(shorter)), { lengths: [12, 11] });
});

test("the answer to an exercise is right, and where it starts is not", () => {
  for (const { name, specs } of chapters)
    for (const { text, name: which } of specs.filter(({ kind }) => kind === "exercise")) {
      const answer = specs.find((s) => s.kind === "answer" && s.name === which).text;
      assert.equal(difference(pieceOf(answer), pieceOf(answer)), null, `${name}, ${which}`);
      const start = groovespec.perform(text);
      const found = start.refused ? "refused" : difference(start, pieceOf(answer));
      assert.ok(found && !found.unsure, `${name}, ${which}: ${JSON.stringify(found)}`);
    }
});
