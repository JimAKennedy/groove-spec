---
class: gated
---

# Using the library from JavaScript

Status: current (2026-12-28)

[Chapter 13 of the guide](guide/13-from-javascript-and-python.md) shows how to get the module, perform a spec, play it, and mark a mistake in an editor. **Start there.** This
page has the details that it leaves out.

The module is two files, `groovespec.mjs` and `groovespec-wasm.mjs`, for a page or for Node. It is the C++ library compiled to WebAssembly, so it gives the same answers as
[the command](command.md) and as [an engine in C++](guide/12-your-own-engine.md).

## What a hit has

`hitsBetween` gives a list of hits. A groove without an arrangement goes on for ever, and a piece gives nothing after its end. Each hit has:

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

## A piece holds memory

Call `close` when you are done with a piece. What a closed one said can still be read. A refused one holds nothing, and need not be closed.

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
