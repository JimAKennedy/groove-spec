---
class: generated
---

<!-- Made by tools/make_reference.py. Change what it is made from, and run that. -->

# The JavaScript interface

Everything that `groovespec.mjs` gives, in the words of [the module](../../web/groovespec.mjs). [From JavaScript and Python](../guide/13-from-javascript-and-python.md) shows how to get it and use it, and [Using the library from JavaScript](../javascript.md) has the members of a hit.

## `load()`

A promise of the library. It is made once, however often this is called.

## `Library`

The library, once it is loaded: `load` promises one.

### `perform(text, declaration)`

Performs a spec. With an engine's declaration, refuses what that engine cannot play as well. Each text is a string, or a `Uint8Array` of UTF-8. Close the piece when done with it. Throws when the declaration is itself wrong.

## `Piece`

What one spec plays, or why it is refused: `perform` gives one.

### `json`

The exact text of the result. `JSON.parse` rounds a whole number past 2^53.

### `refused`

What is wrong with the spec, or null: each with a line, a column and a reason.

### `performance`

What the spec plays, as `groovespec json` prints it, or null when it is refused.

### `lanes`

The names of the lanes, in the order of the spec.

### `length`

The length of an arrangement in whole notes, or null for what loops for ever.

### `hitsBetween(from, to)`

The hits from `from` up to but not at `to`, both in whole notes from the start, in order. Each has a `lane`, `at`, its time, a `level` and a `pulse`. The level is 1 for the strongest accent and 0 for none, and pulses count from the start of the entry. A hit also has the `voice`, `step`, `length`, in whole notes, and `dynamic` that it takes, each only where its lane gives one. Blocks end to end give each hit once.

### `close()`

Gives the piece's memory back. What it said can still be read. Calling it again does nothing.
