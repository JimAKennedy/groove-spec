---
class: gated
---

# M017 — design: weights by sieve, and sieves that count from a note

**Slices:** `M017/S02` and `M017/S03` in `docs/plans/weights-by-sieve/ledger.md`
**Classification:** architectural. It adds a schema version and two constructs, and moves a check from reading to evaluating.
**Review:** proposed 2027-01-01, and waiting for the owner

The rules are in `vision.md` and are not said again here. This settles what they leave open. One design covers both slices, since an `origin` may stand inside
a `where`. `M017/S04` is bounded, and its definition of done is its design.

## Writing it

```json
{"lane": "cello", "from": {"ref": "white"}, "origin": "C4",
 "pitch": {"where": [{"weight": 2, "in": {"ref": "minor_triad"}, "origin": "D4"}], "else": 1}}
```

For a cello whose step 0 is E1, `white` has the steps 0, 1, 3, 5, 7, 8, 10, 12 and so on. Those with the weight 2 are 1, 5, 10, 13, 17 and 22, which are F, A and D.

## S02: `where` and `else`

**The order of evaluation.** For such a law, each step is the first thing that can be refused:

1. the `from`, as now;
2. each `in` of the `where`, in the order written, looked through over the lane's range;
3. the sum of the weights;
4. the `loop`, as now;
5. each item of the `then`: its `from`, and then the sum against that scale. The `in`s are not looked through again, since the range is the same.

**Where each refusal points.**

| Fault | Kind | Place |
|---|---|---|
| `where` without `else`, or `else` without `where` | malformed | the value of `pitch` |
| Another key beside them, a step included | malformed | that key's value |
| `where` is not a list, or is empty | malformed | the `where` |
| An item that lacks `weight` or `in` | malformed | the item |
| A `weight` or an `else` that is not an integer from 0 to 2147483647 | malformed | that value |
| An `in` that is a level of the meter, which has no steps | malformed | as for a `from` |
| An `in` that cannot be worked out | as for a `from` | `/statements/<i>/law/pitch/where/<k>/in` |
| The weights add up to 0, or to more than 2147483647 | `invalid-argument` | `/statements/<i>/law/pitch`, whichever scale it is |
| The form in an earlier version | malformed | as today, and the reason says that it needs version 9 |

- **The sum has one rule.** Weights that are all 0 could be refused by reading alone, but they are refused with the other sums. A fault then has one kind and one place.
- **For a scale of a `then`** the sum is refused at the `pitch`, as a number is that the later scale lacks. The reason names the bar.

**What an engine must have.** The operators in each `in` come after those in the `from` and before those in the `then`, as in a `pitch` statement. There is no new capability, and a declaration stays at version 7.

**In the library** a `Law` keeps the `where` and the `else` as written, and has no weights by step. They are worked out when it is performed. So the formula is there for whoever reads the document.

**On the page of a spec** the line is: "Pitch, in steps, by chance: those in `c_major_triad` (weight 2), the others (weight 1)".

## S03: `origin`

**Where it may stand.** Beside `from` in a `pitch` statement and in a law for `pitch`, in an item of their `then`, and beside `in` in an item of a law's `where`. The `where` of a `pitch` *statement* is
another thing: its `in` counts pulses, so it has none.

**When it has nothing to count.** The proposal refuses one in a law with neither a `from` nor a `where`. But a law or a statement may have a `then` and no `from`, and its scales take the `origin` of the law. So it is refused only where there is no `from`, no `then` and, in a law, no `where`.

**It is judged by reading.** The lane's `origin` and `unit` are in the document, so whether the distance is a whole number of steps is known without evaluating anything. Each fault is malformed, as a step outside the range is:

| Fault | Place |
|---|---|
| It is not a note | the `origin` |
| The lane has no `origin` to measure from | the `origin` |
| The distance is not a whole number of the lane's units, or is beyond 64 bits | the `origin` |
| There is nothing for it to count | the `origin` |

**It asks nothing of an engine.** A sieve with an `origin` is the same sieve turned, but the author wrote no `rotate`. So `rotate` is not counted among the operators, and an engine without it plays the piece. It is given steps either way.

**In the library** the note is kept as written, where it stands. What it turns the sieve by is worked out when the document is performed, and the pattern is not rewritten.

**On the page of a spec** the words "counted from D4" follow the name of the sieve.

## Versions

- Both are read from `schemaVersion` 9, which the first task of S02 begins. Every case that performs gives the same result with its version raised to 9.
- `main` is not released between the slices. The release is 9.0.0, when M017 is whole.
- The cases that use version 9 as the one not known yet move to version 10.

## Checked by

- Cases whose expected weights come from a script that uses neither evaluator: it writes the law out step by step and turns each sieve by hand.
- The Python evaluator, written from the design and the cases and not from the C++.
- Random specs with both forms, the two evaluators compared. Each is also compared with the same spec written the long way.
- A planted fault in each of these comparisons, seen to fail.
- **A small public piece**, `examples/pieces/two-chords.json`: a flute and a cello over one scale, first over C major and then over D minor, where one `minor_triad` and one `white` serve both lanes. A test holds its MIDI file to that of the same piece written out in version 8.
- The owner's own trial piece, compared by hand and recorded without it.

## Left out

Weights that move, and the same form for voices, lengths and marks, as the proposal says.
