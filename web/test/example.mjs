// SPDX-License-Identifier: Apache-2.0
// The code that chapter 13 of the guide shows. It is run as a test, so what the chapter says works.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";

const { load } = await import(pathToFileURL(process.env.GROOVESPEC_MODULE));
const text = readFileSync(new URL("../../examples/specs/toms-build.json", import.meta.url), "utf8");
const shown = [];
const show = (message) => shown.push(message);

// region:perform
const groovespec = await load();
const piece = groovespec.perform(text);
if (piece.refused) {
  for (const { line, column, reason } of piece.refused) show(`${line}:${column}: ${reason}`);
} else {
  show(`${piece.lanes.join(", ")}: ${piece.length ?? "endless"} whole notes`);
}
// endregion:perform
assert.deepEqual(shown, ["ride, kick, toms: 12 whole notes"]);

// region:ahead
// Call `more` from a timer, a few times in every `AHEAD` seconds. `now` is the time on the
// audio clock, `started` the time on it at which the piece began, and `play` takes a hit
// and the time on that clock at which it must sound.
const AHEAD = 0.2;
function scheduler(piece, bpm, started, play) {
  const secondsToAWholeNote = 240 / bpm; // a beat is a quarter note
  let done = 0;
  return function more(now) {
    const until = (now + AHEAD - started) / secondsToAWholeNote;
    if (until <= done) return;
    for (const hit of piece.hitsBetween(done, until))
      play(hit, started + hit.at * secondsToAWholeNote);
    done = until;
  };
}
// endregion:ahead
const played = [];
const more = scheduler(piece, 120, 10, (hit, when) => played.push([hit.lane, when]));
for (let now = 10; now < 12; now += 0.03) more(now);
const inOneGo = piece.hitsBetween(0, 1).map((hit) => [hit.lane, 10 + hit.at * 2]);
assert.ok(inOneGo.length > 0);
assert.deepEqual(played.slice(0, inOneGo.length), inOneGo);

// region:close
piece.close();
// endregion:close

// region:column
function indexOf(text, line, column) {
  const lines = text.split("\n");
  const before = lines.slice(0, line - 1).reduce((sum, each) => sum + each.length + 1, 0);
  return before + [...lines[line - 1]].slice(0, column - 1).join("").length;
}
// endregion:column
const wrong = '{"schemaVersion": 1,\n "𝄞": 5}';
const [fault] = groovespec.perform(wrong).refused;
assert.equal(wrong.slice(indexOf(wrong, fault.line, fault.column))[0], "5");
