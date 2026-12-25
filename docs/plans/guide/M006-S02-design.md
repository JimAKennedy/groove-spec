---
class: gated
---

# M006/S02 — design: the library from JavaScript

**Slice:** `M006/S02` in `docs/plans/guide/ledger.md`
**Classification:** architectural. A public interface that the guide, and any web engine, builds on.
**Review:** approved 2026-12-24. See `M006-decisions.md`.

## What a caller writes

```js
import { load } from "./groovespec.mjs";

const groovespec = await load();
const piece = groovespec.perform(text, declaration); // the declaration is optional
if (piece.refused) show(piece.refused);
else for (const hit of piece.hitsBetween(0, 0.25)) play(hit);
piece.close();
```

| | |
|---|---|
| `load()` | A promise of the library. It can be called again, and compiles once |
| `perform(text, declaration)` | Each is a string, or a `Uint8Array` of UTF-8. Gives a piece. Throws an `Error` with the library's sentence when the declaration is itself wrong |
| `piece.refused` | The refusals as the command gives them, each with `kind`, `line`, `column` and `reason`; or `null` |
| `piece.performance` | What `groovespec json` prints for a valid spec, as an object; or `null` |
| `piece.json` | The exact text of either. JavaScript rounds a whole number past 2^53, and the text does not |
| `piece.lanes` | The names of the lanes, in the order of the spec. The performance of a piece has them passage by passage, and not in one list |
| `piece.length` | The length of an arrangement in whole notes, or `null` for a groove that loops for ever |
| `piece.hitsBetween(from, to)` | The hits, by time and then in the order of the lanes: `{ lane, at, level, pulse }` |
| `piece.close()` | Frees the piece's memory. A second call does nothing. `hitsBetween` after it throws |

## Rules

- **Times are numbers, in whole notes from the start of the piece.** The time of a hit is its exact time rounded once
  to a double, and it is that number which is compared: a hit is given when `from <= at` and `at < to`. So blocks laid
  end to end give each hit once, whatever the numbers are.
- `pulse` counts from the start of the entry, or of the spec when it loops. `level` is 1 for the strongest accent and 0
  for none, as `heard` gives it.
- An arrangement gives nothing after its end. An empty span gives nothing.
- **`RangeError`**, before anything is worked out, for: a time that is not a finite number, is below 0, or a `to` below
  `from`; a span that holds more than 2^20 pulses, counted over every lane, silent ones included; and one that reaches a pulse past
  2^53, which a JavaScript number cannot count.
- A refusal's `column` counts Unicode characters, as design §4.2 has it, and an index into a JavaScript string does not. The
  document says so and shows the conversion.
- `hitsBetween` allocates. Call it a little ahead of time from the page and not inside an audio callback.
- A refused piece holds no memory in the library, and closing it is allowed.

## How it is built

- `web/binding.cpp`, C functions over `perform`, `heard`, and the command's `toJson` and `place`. `include/` and `src/` do not change.
- `web/groovespec.mjs`, written by hand: the whole public interface. It copies text in and results out.
- `web/CMakeLists.txt`, entered only under Emscripten and when the tools are built. It makes `groovespec-wasm.mjs`, with
  the WebAssembly inside it, and puts `groovespec.mjs` beside it. Those two files are the module.
- One file and not two, though a third larger: nothing is fetched, so a server's content types and a bundler's paths do not
  matter. Nothing else is needed at run time.

## How it is proved

- **Against Python, over every conformance case and every spec in `examples/`:** the text of `piece.json`, and the hits of blocks of
  uneven length, at the start, around each change of entry and at the end. The same check runs under Node and in Chrome.
- **By itself:** the errors, `close`, the order of the lanes, and blocks end to end against one long block.
- `check_documented.py` refuses a public name that `docs/javascript.md` does not explain, and the excerpts there are copied from code
  the tests run.
- Chrome is what is installed: GitHub's Ubuntu image has it. Where there is none the test fails and says so; it is never skipped.

## Approaches considered

| | For | Against |
|---|---|---|
| **A piece that stays in WebAssembly, and `close` (chosen)** | A block is worked out by the library's own `heard`, from the exact pulses | The caller must close it |
| Give all hits at once | No memory to free | A groove that loops has no end, and a long arrangement has too many |
| `heard` written again in JavaScript, over the JSON | No memory to free, no call for each block | A third evaluator to keep right |
| Free it when the garbage collector finds it | Nothing to call | It runs late or never, and a page that checks at every key would grow |

## Not in it

The editor, the grid, sound and exercises, which are S03; `needs` and `show` from JavaScript; a package for npm.
