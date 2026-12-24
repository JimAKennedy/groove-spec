---
class: gated
---

# M002/S03 — design: a groove is an arrangement of passages

**Slice:** `M002/S03` in `docs/plans/language-v1/ledger.md`
**Classification:** architectural. It changes the document's shape and makes a
performance finite.
**Review:** approved 2026-12-23. See `M002-decisions.md`.

## Writing it

```json
{
  "schemaVersion": 2,
  "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "hat": {"pulse": "1/16"}}},
  "meter": "4/4",
  "passages": {
    "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]},
    "B": {"meter": "3/4",
          "statements": [{"play": {"lane": "hat", "pattern": {"euclid": [6, 12]}}}]}
  },
  "arrangement": [
    {"passage": "A", "bars": 8},
    {"passage": "B", "bars": 12},
    {"passage": "A", "pulses": 64, "of": "kick"}
  ]
}
```

- A version 2 document has `statements`, or both `passages` and `arrangement`. Mixing
  them, or having one of the pair without the other, is malformed.
- A passage has `statements`, as at the root, and may have its own `meter`, which
  replaces the document's in it. A lane has at most one `play` in each passage.
- A lane a passage does not play is silent in it, so under an arrangement no lane is
  `unconstrained`.
- `arrangement` is a list, not empty. An entry gives its length as `bars`, or as
  `pulses` `of` a declared lane; both are integers of at least 1.
- An entry naming an undeclared passage or lane is malformed at that value, as a `play`
  naming an undeclared lane is. So is `bars` where no meter is in force.
- A passage the arrangement does not use is legal, and is still evaluated.

**The vision's open questions**

| Question | Answer |
|---|---|
| Lengths in pulses | Yes, as pulses of a named lane |
| Repeats | None: name the passage again. Whether the whole repeats is the engine's |
| Local pattern names | No: `patterns` is shared by the document |
| A different pulse per passage | No: a lane keeps the pulse the ensemble gives it |
| `section` | Stays reserved, for goals over a span; a passage does not use the name |

## What it means

Each passage counts pulses from its own start, so its first pulse is pulse 0 of every
pattern in it and of its meter. A passage starts where the one before it ends. A
pattern longer than its passage is cut off at the end.

A length must be a whole number of pulses of every lane the passage plays. Otherwise
it is refused with a new kind, `passage-length`, located at the entry, with the
passage as `name` and the first such lane, in the passage's statement order, as `lane`.

## Evaluation order

The document's meter; then each passage in the order written, its meter and then its
statements; then named patterns nothing reached; then each entry's length, in order.
Refusals are located as at the root, under `/passages/<name>`. Times beyond 64 bits
meet the evaluator's own limit, `period-too-long`, at the entry.

## What a performance gives

Each passage once, as its lanes repeat, then the order, starts and lengths:

```json
{"passages": {"A": {"lanes": {"kick": {"…": "…"}}, "meter": {"…": "…"}}, "B": {"…": "…"}},
 "arrangement": [{"passage": "A", "start": "0/1", "length": "8/1"},
                 {"passage": "B", "start": "8/1", "length": "9/1"},
                 {"passage": "A", "start": "17/1", "length": "4/1"}]}
```

Starts and lengths are in whole notes, since no one pulse need fit every start. A hit
at pulse *p* of a lane falls at *start + p × pulse*, for every *p* below the passage's
length. The library gives each hit's time from this with one function, and the result
stays small however long the arrangement is.

`passages` lists only the lanes each one plays. A document without an arrangement
performs exactly as before.

## Capabilities

A version 2 declaration may say `"arrangement": true`; without it, and in version 1, an
engine has none. A document with an arrangement then needs it, refused as
`"unsupported": "arrangement"`, first after `lanes`, naming no statement. An engine that
only loops would otherwise accept a document and play part of it (principle 10).

The other checks run for each passage in the order written, and their refusals gain a
`passage` field beside `statement`. The period checked is the lane's own, as in §4.1,
even where a short passage would cut it off.

## Checked by

The A 8, B 12, A 4 arrangement in 4/4 with 1/16 lanes, starting at 0, 8 and 20 whole
notes, which are pulses 0, 128 and 320; a 7/8 passage counted 2+2+3 among 4/4 ones; a
silent lane; a cut-off pattern; a length in pulses with no meter; an unused passage, valid
and invalid; and each refusal above.
