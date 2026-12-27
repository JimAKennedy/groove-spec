// SPDX-License-Identifier: Apache-2.0
// The JavaScript interface by itself. compare_web.py compares its results with Python's.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";
import { pathToFileURL } from "node:url";

// The library's memory, to see that closing a piece gives it back.
let memory;
const instantiate = WebAssembly.instantiate;
WebAssembly.instantiate = async (...given) => {
  const made = await instantiate(...given);
  const { exports } = made.instance ?? made;
  memory = Object.values(exports).find((e) => e instanceof WebAssembly.Memory);
  return made;
};

const { load } = await import(pathToFileURL(process.env.GROOVESPEC_MODULE));
const groovespec = await load();
const file = (name) => readFileSync(new URL(`../../examples/${name}`, import.meta.url), "utf8");

const loop = (lanes) =>
  JSON.stringify({
    schemaVersion: 1,
    ensemble: { lanes: Object.fromEntries(lanes.map(([name, pulse]) => [name, { pulse }])) },
    statements: lanes.map(([lane, , pattern]) => ({ play: { lane, pattern } })),
  });
const FOUR = loop([["kick", "1/16", { euclid: [4, 16] }]]);

test("a loop is performed", () => {
  const piece = groovespec.perform(FOUR);
  assert.equal(piece.refused, null);
  assert.deepEqual(piece.performance.lanes.kick.onsets, [0, 4, 8, 12]);
  assert.deepEqual(JSON.parse(piece.json), piece.performance);
  assert.equal(piece.length, null);
  assert.deepEqual(piece.lanes, ["kick"]);
  piece.close();
});

test("a piece has a length, and its lanes in the order of the spec", () => {
  const piece = groovespec.perform(file("pieces/club.json"));
  assert.equal(piece.length, 64);
  assert.deepEqual(piece.lanes, [
    "kick", "clap", "snare", "hat", "open_hat", "conga", "toms", "crash",
  ]);
  piece.close();
});

test("the lanes of a piece are in the order of the spec, and not of its passages", () => {
  const play = (lane) => ({ play: { lane, pattern: { euclid: [1, 1] } } });
  const piece = groovespec.perform(
    JSON.stringify({
      schemaVersion: 2,
      ensemble: { lanes: { c: { pulse: "1/4" }, a: { pulse: "1/4" }, b: { pulse: "1/4" } } },
      passages: { A: { statements: [play("b")] }, B: { statements: [play("a"), play("b")] } },
      arrangement: ["A", "B"].map((passage) => ({ passage, pulses: 4, of: "b" })),
    }),
  );
  assert.deepEqual(piece.lanes, ["c", "a", "b"]); // c, which nothing plays, too
  assert.equal(piece.length, 2);
  piece.close();
});

test("a refusal has its place and its sentence", () => {
  const piece = groovespec.perform(file("specs/toms-wrong.json"));
  assert.equal(piece.performance, null);
  assert.equal(piece.refused.length, 1);
  const [{ line, column, reason, kind }] = piece.refused;
  assert.deepEqual(
    [line, column, reason, kind],
    [15, 43, "euclid: more hits than steps", "invalid-argument"],
  );
  assert.deepEqual([piece.length, piece.lanes], [null, []]);
  piece.close();
});

test("what an engine lacks has a place too", () => {
  const piece = groovespec.perform(
    file("specs/toms-build.json"),
    file("specs/small-engine.json"),
  );
  assert.deepEqual(
    piece.refused.map((r) => [r.kind, r.line, r.column]),
    [11, 14, 16].map((line) => ["missing-capability", line, 6]),
  );
});

test("a declaration that is wrong is an error", () => {
  assert.throws(() => groovespec.perform(FOUR, "{}"), {
    name: "Error",
    message: /capabilitiesVersion is required/,
  });
});

test("text is a string or its bytes", () => {
  const spec = loop([["é𝄞", "1/16", { euclid: [4, 16] }]]);
  const [a, b] = [spec, new TextEncoder().encode(spec)].map((text) => groovespec.perform(text));
  assert.match(a.refused[0].reason, /: é𝄞$/); // no lane may have that name
  assert.equal(a.json, b.json);
  assert.equal(groovespec.perform("").refused[0].kind, "malformed");
  for (const wrong of [5, null, undefined, {}])
    assert.throws(() => groovespec.perform(wrong), TypeError);
  assert.throws(() => groovespec.perform(FOUR, 5), TypeError);
});

test("pieces do not disturb each other, and closing twice does nothing", () => {
  const a = groovespec.perform(FOUR);
  const b = groovespec.perform(file("pieces/club.json"));
  a.close();
  a.close();
  assert.equal(b.length, 64);
  assert.deepEqual(a.lanes, ["kick"]);
  b.close();
});

test("load gives one library", async () => {
  assert.equal(await load(), groovespec);
});

test("closing gives the memory back", () => {
  const text = file("specs/toms-build.json");
  const engine = file("specs/small-engine.json");
  const many = (count) => {
    for (let i = 0; i < count; ++i) {
      groovespec.perform(text).close();
      groovespec.perform(text, engine);
      assert.throws(() => groovespec.perform(text, "[]"));
    }
    return memory.buffer.byteLength;
  };
  assert.equal(many(1000), many(9000));
});

const times = (hits) => hits.map((hit) => hit.at);

test("a loop goes on for ever", () => {
  const piece = groovespec.perform(FOUR);
  assert.deepEqual(piece.hitsBetween(0, 1), [
    { lane: "kick", at: 0, level: 0, pulse: 0 },
    { lane: "kick", at: 0.25, level: 0, pulse: 4 },
    { lane: "kick", at: 0.5, level: 0, pulse: 8 },
    { lane: "kick", at: 0.75, level: 0, pulse: 12 },
  ]);
  assert.deepEqual(times(piece.hitsBetween(1000, 1001)), [1000, 1000.25, 1000.5, 1000.75]);
  piece.close();
});

test("a law keeps the hits that groovespec show draws, wherever a block starts", () => {
  const piece = groovespec.perform(file("specs/chance.json"));
  const bars = piece.hitsBetween(0, 3).filter((hit) => hit.lane === "hat");
  const drawn = Array.from({ length: 48 }, (_, p) => (bars.some((hit) => hit.pulse === p) ? "x" : "."));
  assert.equal(drawn.join(""), "xxx.x.x.x..xxx.." + "x..xx...xxxxx..x" + "x.xxx.xxxxxxxx.x");
  assert.deepEqual(piece.hitsBetween(2, 3).filter((hit) => hit.lane === "hat"), bars.filter((hit) => hit.at >= 2));
  // The result has every hit as if there were no law, and what is drawn beside them.
  assert.deepEqual(piece.performance.lanes.hat.onsets.length, piece.performance.lanes.hat.period);
  assert.deepEqual(piece.performance.lanes.hat.laws[0].keep, "1/2");
  piece.close();
});

test("a hit has the voice, step, length and dynamic it takes, and only those its lane gives", () => {
  const piece = groovespec.perform(
    JSON.stringify({
      schemaVersion: 6,
      seed: 7,
      ensemble: {
        lanes: {
          cello: {
            pulse: "1/4", voices: ["bow", "pluck"], lengths: ["1/8", "3/16"], dynamics: ["mf", "pp"],
            pitch: { unit: "1/24 octave", origin: "C3", range: [-24, 24] },
          },
          hat: { pulse: "1/2" },
        },
      },
      statements: [
        { play: { lane: "cello", pattern: { euclid: [4, 4] } } },
        { play: { lane: "hat", pattern: { euclid: [1, 2] } } },
        { voice: { lane: "cello", cycle: ["pluck", "bow"] } },
        { pitch: { lane: "cello", cycle: [0, -5] } },
        { length: { lane: "cello", cycle: ["1/8", "3/16"] } },
      ],
    }),
  );
  assert.deepEqual(piece.hitsBetween(0, 0.5), [
    { lane: "cello", at: 0, level: 0, pulse: 0, voice: "pluck", step: 0, length: 0.125, dynamic: "mf" },
    { lane: "hat", at: 0, level: 0, pulse: 0 },
    { lane: "cello", at: 0.25, level: 0, pulse: 1, voice: "bow", step: -5, length: 0.1875, dynamic: "mf" },
  ]);
  piece.close();
});

test("a block has its start and not its end", () => {
  const piece = groovespec.perform(FOUR);
  assert.deepEqual(times(piece.hitsBetween(0, 0.25)), [0]);
  assert.deepEqual(times(piece.hitsBetween(0.25, 0.25)), []);
  assert.deepEqual(times(piece.hitsBetween(0.25, 0.5)), [0.25]);
  piece.close();
});

test("blocks end to end give each hit once", () => {
  const piece = groovespec.perform(
    loop([
      ["a", "1/3", { euclid: [2, 3] }],
      ["b", "1/7", { euclid: [3, 5] }],
    ]),
  );
  const blocks = [];
  for (let i = 0; i < 1000; ++i) blocks.push(...piece.hitsBetween(i * 0.0173, (i + 1) * 0.0173));
  assert.ok(blocks.length > 80);
  assert.deepEqual(blocks, piece.hitsBetween(0, 1000 * 0.0173));
  piece.close();
});

test("a piece ends, and counts pulses from the start of each entry", () => {
  const piece = groovespec.perform(file("pieces/club.json"));
  assert.deepEqual(piece.hitsBetween(64, 1000), []);
  assert.ok(piece.hitsBetween(63, 1000).length > 0);
  const kick = (from, to) => piece.hitsBetween(from, to).filter((hit) => hit.lane === "kick");
  assert.deepEqual(kick(7.75, 8.25), [
    { lane: "kick", at: 7.75, level: 0, pulse: 124 },
    { lane: "kick", at: 8, level: 1, pulse: 0 },
  ]);
  assert.deepEqual(
    piece.hitsBetween(32, 32.0625).map((hit) => hit.lane),
    ["kick", "hat", "toms", "crash"],
  );
  piece.close();
});

test("a span that cannot be answered is refused", () => {
  const piece = groovespec.perform(FOUR);
  const most = 2 ** 20 / 16;
  assert.equal(piece.hitsBetween(0, most).length, most * 4);
  for (const [from, to] of [
    [NaN, 1], [0, NaN], [0, Infinity], [-1, 1], [2, 1], ["0", 1], [0],
    [0, most + 1 / 16], [1e18, 1e18], [0, 1e18],
  ])
    assert.throws(() => piece.hitsBetween(from, to), RangeError, `${from} to ${to}`);
  piece.close();
});

test("a piece that is closed or refused has no hits to give", () => {
  const piece = groovespec.perform(FOUR);
  piece.close();
  assert.throws(() => piece.hitsBetween(0, 1), { name: "Error", message: /closed/ });
  assert.throws(() => groovespec.perform("").hitsBetween(0, 1), { name: "Error", message: /refused/ });
});
