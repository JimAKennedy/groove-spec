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
