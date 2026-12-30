---
class: gated
---

# M016 — design: a section has a length of its own

**Slices:** `M016/S01` and `M016/S02` in `docs/plans/voices-and-chance/ledger.md`
**Classification:** S01 is bounded, a change to the example engine alone. S02 is architectural: it adds a schema version, and changes what a cell of a grid stands for.
**Review:** S02 approved 2026-12-30. The owner then asked for the rest in S01, which is under "A bar that MIDI cannot write". See `M016-decisions.md`.

## S01: the last bar of an entry

An entry can end within a bar. Its last bar is then made as long as what is left, so that the next entry starts on a bar line. This is about the MIDI file and not the language: a spec says when an entry ends (§3.7), and that does not change.

**A bar that MIDI can write.** What is left is written in the unit of the meter, or in the first finer one that fits it exactly: 1/2 is 2/4 in a meter of 4/4, 5/16 is 5/16, and 7/8 is 7/8. Units go down to 1/64. The meter's own signature comes back with the next entry.

**A bar that MIDI cannot write.** A MIDI time signature counts halves, quarters, eighths and so on, so 2/3 of a whole note has none. The bar is then the shortest one that MIDI can write and that holds what is left, and **a rest fills the difference**.

- **Everything after the rest is later by its length.** No note within the entry moves, and none is lost or changes its length, pitch or velocity. The rests of several entries add up.
- The engine names each such entry, and says how long its last bar and its rest are. It never does this silently.
- The last entry of a piece is treated like any other. There the rest only makes the file longer.
- An entry with no meter has no bars, and one whose meter MIDI cannot write has no signature today. Neither gets a bar or a rest.

Units stop at 1/64, since a DAW may offer nothing finer. So 2/3 becomes 43/64 with a rest of 1/192.

***Akea* writes its own rest.** Of all the cases, examples and studies, one entry would need the engine's: the second of *Akea*, 44 notes of 1/12, which leaves 2/3 after three bars. There the rest goes into the spec, as the owner chose: the entry
gets a 45th pulse, and the pattern leaves that pulse out, `{"complement": {"residue": [45, [44]]}}`. If only the length changed, the cycle of steps would come round and the first note would sound again. The last bar is then 3/4, and what follows is one triplet
eighth later, 320 ticks. So the engine's own rest is checked with a spec made for it.

**Markers.** Each entry has one at its start, with the name of its passage and which playing it is of how many: `field 3 of 28`.

## S02: writing it

```json
{"schemaVersion": 8, "seed": 1957, "meter": "4/4",
 "arrangement": [
   {"passage": "intro", "bars": 4},
   {"passage": "field", "length": "13/2", "times": 28},
   {"passage": "coda", "pulses": 30, "of": "piano"}]}
```

An entry gives its length in exactly one of three ways: `bars`, `pulses` with `of`, or `length`. It may have `times` with any of them.

## `length`

- **A fraction of a whole note, written as a pulse is:** `"13/2"`, two integers of at least 1. It is read reduced, so `"26/4"` is the same. Six whole notes are `"6/1"`, as everywhere else in the language.
- It needs no meter and names no lane.
- Anything else in its place is `malformed` at `/arrangement/<i>/length`. None of the three ways, or more than one, is `malformed` at the entry, as today.
- An entry must still last a whole number of pulses of every lane that its passage plays. Otherwise it is a `passage-length`, as today.

## `times`

- **An integer of at least 1,** and 1 when absent. Anything else is `malformed` at `/arrangement/<i>/times`.
- **An entry with `times` means that many entries written out, one after the other.** That is the whole rule. Starts, playings, draws and refusals of an engine all follow from it.
- A **section** is one playing of an entry. So an entry without `times` is one section, and `"times": 28` is 28.
- A row of a grid has a cell for each section. A cell of two moves over its own section.
- **A performance gives the sections, and not `times`.** Its `arrangement` has 28 items for the entry above. So no engine that reads a performance has to change.

## What the definition of done asks to settle

| Question | Answer | Why |
|---|---|---|
| Which lengths are refused | Those above, and nothing new | A length is judged as one in bars is |
| What `maxEntries` counts | Sections | It says how many an engine holds, and a performance gives it that many. Otherwise the same music would be refused in one way of writing it and not in the other |
| A `times` too large to lay out | The language has no greatest. An evaluator refuses it by its own limit on work, as `too-much-work` at the entry, before it lays anything out | The language has no engine's limits. Without a limit a spec of one line could ask for gigabytes |
| Where a problem in a repeated entry is | At the entry as it is written, `/arrangement/<i>`. A cell is at its own place in the row, which counts sections | It is what the writer has to mend |

The C++ library counts 256 of its units of work for each section after the first of an entry, which with its usual limit allows about 65,000. A spec that writes every entry out is judged as before. The Python evaluator has no limits, as today.

## Versions

Both keys are read from `schemaVersion` 8, and refused before it with a sentence that names version 8. A document of an earlier version performs as before, and with its version raised to 8.
A declaration stays at version 7, since an engine needs nothing new.

## What else changes

- `groovespec page` draws a grid's table from the entries as written. It has to draw it from the sections.
- *Achorripsis* becomes one entry, and names no lane in its arrangement. The other studies keep `of`, since their lengths are one walk up a scale.
- This reopens the choice of M002 that there is no repeat count. It was made before there was a grid, when repeating an entry cost one short line.

## Checked by

- Cases with expected values from a script that uses neither evaluator. Each one with `times` is paired with its entries written out.
- A Python evaluator written from the design, the schemas and the cases alone.
- Random specs with both keys, the two evaluators compared, and each spec with `times` compared with the same one written out.
- *Achorripsis* by its notes, compared with those of S01.

## Left out

- **Repeating a group of entries,** as in a verse and a chorus three times. It would need nesting, and nothing has asked for it.
- **A grid that holds its own sections,** which the ledger accepts as VC50.
