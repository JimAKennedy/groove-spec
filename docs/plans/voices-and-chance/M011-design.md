---
class: gated
---

# M011 — design: a field can change as it plays

**Slices:** `M011/S01` and `M011/S02` in `docs/plans/voices-and-chance/ledger.md`
**Classification:** architectural. It adds a schema version, an operator, lanes that are one thing and then another, and a law written across a whole piece.
**Review:** approved 2026-12-27, with `wrap` as what happens where nothing is said, at the owner's choice. See `M011-decisions.md`.

One design covers both slices, since each makes something that was fixed for a passage depend on the time.

## Writing it

```json
{"schemaVersion": 7, "seed": 7, "meter": "4/4",
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/16", "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-24, 24]}},
   "rim":   {"pulse": "1/16"}}},
 "patterns": {
   "field": {"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"residue": [1, [0]]}}},
     {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field"}, "again": "repeat",
              "then": [{"at": 4, "from": {"moduli": [{"ref": "field"}, {"8": 11, "5": 13}]}}]}},
     {"play": {"lane": "rim", "pattern": {"euclid": [16, 16]}}}]}},
 "arrangement": [{"passage": "A", "bars": 8}, {"passage": "A", "bars": 8}, {"passage": "A", "bars": 8}],
 "grid": {"again": "redraw", "keep": {
   "cello": ["1/8", ["1/8", "1/2"], "1/4"],
   "rim":   ["0/1", "1/16", ["1/16", "1/1"]]}}}
```

The cello's scale turns after four bars of each passage. Across the three sections the cello is sparse, then grows, then settles, while the rim enters late and fills up.
A document that uses none of this is written, played and given as before.

## S01: changing moduli

**The operator.** `{"moduli": [P, {"8": 7, "5": 6}]}` is *P* with each modulus 8 in its formula made 7 and each 5 made 6. It is a pattern expression, so it can stand wherever one can: in a `play`, in a `from`, under
`patterns`, inside another operator.

- It changes the `residue` parts of *P*, those reached through a `ref` too, and leaves everything else as it is. All changes are made at once, so `{"11": 13, "13": 11}` exchanges two moduli.
- **It acts on the formula, and not on the set.** Two ways of writing one sieve can become two different sieves. The document keeps the formula and the change, and neither is replaced by its members.
- A modulus that *P* does not have is refused, since it is likely a slip.

**A remainder with no room.** Going from 8 to 7, remainder 7 has no class of its own. It **wraps**: it is taken modulo the new modulus, so 7 becomes 0. A third item says otherwise: with `"drop"`,
`{"moduli": [P, {"8": 7}, "drop"]}`, it is left out. `"wrap"` may be written too, and changes nothing. A remainder that lands on one already there is the same class, and counts once. A `residue` that loses every remainder is silent.

**What published sources show.**

| Work | Change | What became of the remainders |
|---|---|---|
| *Psappha*, from pulse 40 | 8 to 7, 5 to 6 | Kept as they were. The old 7 is written 7 modulo 7, which is the class of 0. One remainder, 6 where it stood with 5, was taken out though it fits |
| *Nomos Alpha* | (11, 13) to (13, 11) | Changed as well, by hand: {3, 5, 7, 9} modulo 13 became {2, 4, 7, 9} modulo 11 |

The first is in Besada, Barthel-Calvet and Pagán Cánovas (2021), p. 9, after Flint (1993), and the second in Besada (2022), §5.12 to §5.14, after Xenakis (1992). Both keep the operations of the formula and change its numbers.
So `wrap` is what the printed formula of *Psappha* comes to, and the operator alone does not give Xenakis's sieve: it gives his 24 onsets in 42 pulses and three more, at 20, 27 and 34. A change with adjustments by hand stays what it is today, a second
formula. That answers the open question of §10: the operator earns its place as a way to vary a sieve, not as a transcription of either work.

**Changing within a passage: `then`.** A `play`, a `pitch` statement and a law for `pitch` may have `then`, a list of changes. Each has `at`, a number of bars after the start, and a new `pattern` or `from`.

- **From that bar on, the lane is what it would be if the new pattern had stood there from the start.** That is the whole rule. Accents, voices, laws and processes follow from it, and playback can start anywhere.
- So the new pattern counts from the start of the passage and not from the change. A pattern that should begin at the change is put there with `rotate`.
- A law draws with the same key throughout. A line keeps its shape while its scale turns, as with `like`.
- `at` is above 0, and each is later than the one before.
- The new pattern may be any pattern, not only one with changed moduli.

## S02: density

**A chance that moves.** `{"law": {"lane": "hat", "keep": "1/8", "to": "1/2", "span": [0, 8]}}` goes from an eighth to a half over eight bars.

- `span` is as in a construction. Before it the chance is `keep`, and after it `to`.
- **It moves with every pulse and in a straight line**, computed exactly. A pulse has the draw it always had, so while the chance rises no hit is lost: each pulse that would have sounded at the lower chance still does.
- It goes with `in`, `loop`, `again` and `like`.

**A grid.** `grid`, at the root of a document with an arrangement, has a row for each lane it names and a column for each entry of the arrangement, its **sections**.

- A cell is a chance as in `keep`, or two, `["1/8", "1/2"]`, which move in a straight line over that section. `null` leaves the lane as its passage has it.
- **Each cell is a law** for that lane in that section, with the same key and the same draws as the law written in the passage. `again` is given once for the grid, and is required.
- What may sound in a cell is what the lane's `play` has in that section's passage. So sections can differ in pattern and scale as well as density.
- A row has as many cells as there are entries. A lane in the grid has no `keep` law of its own in a passage where a cell concerns it.

## What a performance gives

- A lane that changes gives itself as it starts, and `then`: each time it changes, in whole notes, and the whole lane as it is from there. An engine holds each as it holds any lane.
- A law with a moving chance gives `keep`, `to` and its span in whole notes.
- An entry of the arrangement gives the laws that the grid sets in it, by lane, each complete with its key. So every cell can be read back.
- `hitAt`, `hitsOf` and the JavaScript hits take all of it into account, and nothing allocates on the audio thread.
- `groovespec show` prints the grid.

## What an engine declares

Version 7 of the declaration: `maxChanges`, how many changes a lane may have in a passage, 0 when absent; `movingKeep` and `grid`, each true or false, and false when absent. The operator `moduli` is declared like any other. Each has a refusal of its own.

## Versions and refusals

Everything here is read from `schemaVersion` 7, and refused before it with a sentence that names version 7. Every case that performs gives the same result with its version raised to 7.

## Checked by

- Cases with expected values from a script that uses neither evaluator, and a Python evaluator written from the design, the schemas and the cases alone.
- The *Psappha* change as a case: the operator with `wrap`, and the paper's own formula for what follows pulse 40.
- Each stretch of a lane that changes compared with the document that has that pattern from the start.
- Each cell of a grid compared with the law written into a passage.
- Random specs with everything here, the two evaluators compared.
- A reader who has not seen the repository writes a piece from the README alone.
- **The owner hears a piece made from a grid.** That is the one planned pause, at the end of S02.

## Left out

- **Changing remainders or operations by a rule.** Neither source does it by one that could be found.
- **Moving weights** of voices, steps, lengths or marks. Only `keep` moves.
- **Crescendos**, which stay an open question of the language design.
- **The guide's chapters**, which are M012's in the guide's ledger.
