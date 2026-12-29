---
class: gated
---

# From JavaScript and Python

**Path: Your own engine.** This is for programmers. You need to know what a spec is, and one of C++, JavaScript and Python.

The two halves of this chapter do not need each other. In JavaScript, in a page or under Node, you can build a player: this guide is one. In Python you can work with specs in a script, and you have a second opinion on what they mean.

Both give what the C++ library gives. The first *is* that library, compiled to WebAssembly. The second was written without sight of it, and the project's checks compare the two. The code below is from programs that the same checks run.

## JavaScript: get the module

There is no package to install, so you build it. You need [Emscripten](https://emscripten.org) and CMake, and a copy of the repository:

```bash
emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF
cmake --build build-wasm --parallel
```

Take `groovespec.mjs` and `groovespec-wasm.mjs` from `build-wasm/web/`, and keep them side by side. The second has the WebAssembly inside it, so nothing more is fetched. A page with a content security policy must allow `wasm-unsafe-eval`.

```js
import { load } from "./groovespec.mjs";
```

## JavaScript: perform a spec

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

- `perform` takes the text of a spec. If you have an engine with limits, give the text of [its declaration](12-your-own-engine.md#say-what-you-can-play) as a second argument, and what it cannot play is refused as well.
- A spec that is wrong is not an exception. Its piece has a list in `refused`, each with [a `kind`](../reference/refusals.md), a `reason` to show a person, and the `line` and `column` where it is. Only a declaration that is itself wrong throws.
- `load` compiles the library once, however often you call it.

**Close a piece when you are done with it.** JavaScript does not know how much of the library's memory a piece holds, so a page that performs a spec at every key would fill up.

<!-- from: web/test/example.mjs region:close -->
```js
piece.close();
```

## JavaScript: play it

`hitsBetween` gives the hits from one time up to another, in whole notes from the start. It includes the first time and not the second, so blocks end to end give each hit exactly once.

A browser's timers are too rough to play a drum on time. Its audio clock is not. So ask for hits a little ahead, from a timer, and give each its exact time on that clock:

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

A hit has a `lane`, a time `at`, and a `level`: 1 for the strongest accent, higher for weaker ones, and 0 for none. For drums that is all you need. [Using the library from JavaScript](../javascript.md#what-a-hit-has) has the rest, and [the JavaScript interface](../reference/javascript-interface.md) has every name.

Do not call it inside an audio worklet: it allocates memory.

## JavaScript: mark a mistake in an editor

A `column` counts characters, and a JavaScript string counts some of them, such as `𝄞`, as two. This gives the index into the text, which is what an editor wants:

<!-- from: web/test/example.mjs region:column -->
```js
function indexOf(text, line, column) {
  const lines = text.split("\n");
  const before = lines.slice(0, line - 1).reduce((sum, each) => sum + each.length + 1, 0);
  return before + [...lines[line - 1]].slice(0, column - 1).join("").length;
}
```

## Python: perform a spec

You need Python 3.10 or later, and nothing else. There is no package here either: put `python/` of the repository on Python's path, or copy `python/groovespec/` beside your script.

<!-- from: python/example.py region:perform -->
```python
from fractions import Fraction
from pathlib import Path

from groovespec import heard, perform


def read(path, declaration=None):
    """What the spec in a file plays. A wrong one raises a ValueError."""
    result = perform(Path(path).read_bytes(), declaration)
    if "refused" in result:
        raise ValueError("\n".join(map(str, result["refused"])))
    return result
```

`perform` takes the bytes of the file, and those of a declaration if you have one. The result is a dictionary, in the form of [§4.3 of the design](../language-design.md). A wrong spec gives one with `refused` in it, and a wrong declaration raises a
`ValueError`.

## Python: list its hits

There is no `hitsBetween`, and the loop is short:

<!-- from: python/example.py region:hits -->
```python
def hits(piece):
    """The hits of an arrangement in order: (when, lane, level)."""
    found = []
    for entry in piece["arrangement"]:
        start, length = Fraction(entry["start"]), Fraction(entry["length"])
        for name, lane in piece["passages"][entry["passage"]]["lanes"].items():
            pulse = Fraction(lane["pulse"])
            for p in range(int(length / pulse)):  # from 0 in each entry
                level = heard(lane, p)
                if level is not None:
                    found.append((start + p * pulse, name, level))
    return sorted(found)
```

Every time in the result is text such as `"1/16"`, and `Fraction` reads it as it is. Stay with fractions, and two lanes that should meet do.

`heard` is the function of [chapter 12](12-your-own-engine.md#play-live), with breaks, builds and shifts taken into account. So do not play a lane's `onsets` directly here either. A groove without an arrangement has its `lanes` at the top of the
result, and goes on for ever, so you choose where to stop.

This is enough to count things in a spec, to draw it, or to compare two.

## What Python leaves out

It exists to check the other one, and that is what it is good at:

- **No sentences.** A refusal has its `kind` and says where it is: a `pointer` into the spec, the `line` and `column` of text that is not JSON, or the statement that needs what an engine lacks. It has no `reason`.
- **No speed.** It is written to be read. Use it in a script, and not to make sound as it runs.
- **No limits.** The library refuses a spec that would take [too long to work out](../reference/refusals.md#too-much-work). This one goes on until it is done. So do not give it specs from strangers.

If you want the sentences in a script, run [the command](../command.md): `groovespec json` prints the same result, with a `reason` in each refusal.

## Try it

Take the spec that you have built up in this guide, or [`toms-build.json`](../../examples/specs/toms-build.json), and count the hits of each lane, in either language. Then compare with what the engine of chapter 12 says for the same file.

<details>
<summary>Answer</summary>

`toms-build.json` has 96 hits of the ride, 48 of the kick and 9 of the toms. That makes 153, as `drums` said.

</details>
