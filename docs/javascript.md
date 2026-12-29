---
class: gated
---

# Using the library from JavaScript

Status: current (2026-12-28)

The library runs in a web page and under Node, as a module of two files with nothing to install. It performs a spec, says
what is wrong with one, and tells your player which hits sound between two times. It is the same C++ library, compiled to WebAssembly,
so it gives the same answers as [the command](command.md) and as [an engine in C++](guide/12-your-own-engine.md).

The code on this page is copied from a program that the tests run.

## Get the module

You need [Emscripten](https://emscripten.org) and CMake:

```bash
emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF
cmake --build build-wasm --parallel
```

Take `groovespec.mjs` and `groovespec-wasm.mjs` from `build-wasm/web/`, and keep them side by side. The second has the
WebAssembly inside it, so nothing more is fetched. A page with a content security policy must allow `wasm-unsafe-eval`.

```js
import { load } from "./groovespec.mjs";
```

## Perform a spec

<!-- from: web/test/example.mjs region:perform -->
```js
const groovespec = await load();
const piece = groovespec.perform(text);
if (piece.refused) {
  for (const { line, column, reason } of piece.refused) show(`${line}:${column}: ${reason}`);
} else {
  show(`${piece.lanes.join(", ")}: ${piece.length ?? "endless"} whole notes`);
}
```

- `perform` takes the text of a spec, and as a second argument, if you have one, the text of
  [your engine's declaration](guide/12-your-own-engine.md#say-what-you-can-play). What your engine cannot play is then refused as well.
- A spec that is wrong is not an exception. It gives a piece whose `refused` lists what is wrong, each with a `line`, a `column`,
  a `kind`, and a `reason` to show a person. Only a declaration that is itself wrong throws, with a sentence that says why.
- `load` compiles the library once, however often you call it.

**Close a piece when you are done with it.** JavaScript does not know how much of the library's memory a piece holds, so a page that performs a
spec at every key would fill up.

<!-- from: web/test/example.mjs region:close -->
```js
piece.close();
```

What a closed piece said can still be read. A refused one holds nothing, and need not be closed.

## Play it

`hitsBetween` gives the hits from one time up to another, in whole notes from the start. It includes the first time and not the
second, so blocks end to end give each hit exactly once. A groove without an arrangement goes on for ever, and a piece gives nothing after its end.

Ask for hits a little ahead of the audio clock, from a timer, and give each its exact time on that clock:

<!-- from: web/test/example.mjs region:ahead -->
```js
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
```

Do not call it inside an audio worklet: it allocates memory.

Each hit has:

| | |
|---|---|
| `lane` | The name of the lane |
| `at` | When, in whole notes from the start of the piece |
| `level` | How strongly: 1 for the strongest accent, higher for weaker ones, and 0 for a hit with no accent |
| `pulse` | Which pulse of its lane, from 0 at the start of the entry, or of the spec when there is no arrangement |
| `voice` | The name of the voice it takes |
| `step` | How many steps from the drum's own sound, or from the lane's `origin`; past 2^53, the nearest that a JavaScript number can hold |
| `length` | How long it lasts, in whole notes, unless the lane's next hit comes sooner |
| `dynamic` | Its mark, from `"ppp"` to `"fff"` |

The last four are there only where the lane gives them, whether a statement chose them or a law drew them. The size of a step is the lane's
`pitchUnit` in `piece.performance`, as a fraction of an octave, and `origin`, if there is one, is the note that step 0 is. So this is the frequency of a hit of a lane that plays
notes, with the pitch of `origin` in hertz as `base` and the unit's two numbers as `p` and `q`: `base * 2 ** (hit.step * p / q)`.

Where a lane changes as it plays, each hit is of the lane as it is then. In `piece.performance` the lane is as it starts, and `then` has the whole of it after each change.

Where a `law` keeps hits by chance, you get those it keeps, the same ones as every engine. In `piece.performance` a lane has all
its hits in one period, as if there were no law, and `laws` beside them. A chance that moves is followed pulse by pulse, and so are the chances that a `grid` gives
each section, which are in the `laws` of the entries of `arrangement`. To hear another draw, change the `seed` in the text of the spec and perform it again.

It throws a `RangeError` for a time below 0 or not finite, for more than 2^20 pulses at once, silent ones included, and for a time past
pulse 2^53 of a lane, which a JavaScript number cannot count.

## Mark a mistake in an editor

A `column` counts characters, and a JavaScript string counts some of them, such as `𝄞`, as two. This gives the index into the text:

<!-- from: web/test/example.mjs region:column -->
```js
function indexOf(text, line, column) {
  const lines = text.split("\n");
  const before = lines.slice(0, line - 1).reduce((sum, each) => sum + each.length + 1, 0);
  return before + [...lines[line - 1]].slice(0, column - 1).join("").length;
}
```

## Everything there is

| Name | What it is |
|---|---|
| `load()` | A promise of the library |
| `perform(text, declaration)` | A piece. Each text is a string, or a `Uint8Array` of UTF-8 |
| `refused` | What is wrong, or `null` |
| `performance` | What the spec plays, in the form of design §4.3, or `null` |
| `json` | The exact text of either. JavaScript rounds a whole number past 2^53, and the text does not |
| `lanes` | The names of the lanes, in the order of the spec |
| `length` | The length of an arrangement in whole notes, or `null` for a groove that goes on for ever |
| `hitsBetween(from, to)` | The hits between two times |
| `close()` | Gives the piece's memory back. Calling it again does nothing |
