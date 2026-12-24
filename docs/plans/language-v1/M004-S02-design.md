---
class: gated
---

# M004/S02 — design: a pattern builds up and thins out

**Slice:** `M004/S02` in `docs/plans/language-v1/ledger.md`
**Classification:** architectural. A lane's hits now depend on where in time it is.
**Review:** approved 2026-12-24. See `M004-decisions.md`.

## Writing it

```json
{"process": {"type": "construction", "lane": "toms", "span": [0, 8]}}
{"process": {"type": "reduction", "lane": "toms", "span": [16, 24]}}
```

`span` is two numbers of bars, `[from, to]`, with 0 ≤ `from` < `to`. They count as a
break's do: from the start of the spec, or of the entry that plays the passage, in bars of
the meter in force. `lane` is one declared lane; two lanes that build need two statements.

## What it means

**The order hits arrive in** is the order of their pulses in the pattern, earliest first.
The hits are those of one period of the play's `pattern` as written, so `euclid [4, 16]`
has four and builds up one at a time, although it repeats every four pulses. Accent
patterns play no part, so adding an accent does not change what is heard to arrive.

**Spread.** With *n* hits and a span of *B* bars, *i* bars into the span the first
⌊*n·i / B*⌋ hits are there, and the number changes only at the start of a bar. Five hits
over eight bars:

| Bar of the span | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | after |
|---|---|---|---|---|---|---|---|---|---|
| `construction` | 0 | 0 | 1 | 1 | 2 | 3 | 3 | 4 | 5 |
| `reduction` | 5 | 4 | 3 | 3 | 2 | 1 | 1 | 0 | 0 |

- A construction starts from silence and is whole exactly when its span ends. A reduction
  starts whole.
- **A reduction is the construction backwards:** *i* bars in, it has the hits a
  construction has with *i* bars still to go. So the last hit to arrive is the first to
  leave, and the first hit of the pattern stays longest. This is the named test.
- With fewer bars than hits, several arrive together. With more, some bars add none. A
  pattern with no hits stays silent.
- The state of any bar follows from its number alone, without playing the bars before it.
- A hit is judged by the bar its time falls in, so a pattern longer than a bar, or one
  that does not fit it, needs no rule of its own. A hit keeps its accent level.

**Before and after.** A construction is silent before its span and whole after it. A
reduction is whole before and silent after. With several on one lane, the one begun last
decides, and before any has begun the first does. Their spans may touch and not overlap;
an overlap is malformed at the later statement.

## What a performance gives

Beside `breaks`, the bar each hit arrives or leaves at, as a time in whole notes, in the
order of `onsets`:

```json
{"onsets": [0, 3, 6, 9, 12],
 "changes": [{"type": "construction", "start": "0/1", "at": ["2/1", "4/1", "5/1", "7/1", "8/1"]}]}
```

A hit is there from its time on in a `construction`, and until it in a `reduction`. An
engine needs no knowledge of how hits were spread, and can start anywhere. The list is as
long as the lane's hits, whatever the span. `changes` are in order of `start`.

## Refusals and capabilities

- Malformed: an undeclared lane; a `span` that is not two integers, or not in order, at
  `span`; an overlap; a span with no meter in force, at `span`.
- An engine names `construction` and `reduction` in `processes`, separately. A refusal is
  as for a break, and gives the `lane`.
- The period checked is still the lane's own.

## Checked by

The table above, both ways; a span with fewer bars than hits; an empty pattern; accents
of a different period; a pattern longer than the bar; a build and then a thinning on one
lane; a passage cut short during a build; each refusal; the mirror as a law over generated
patterns; and the README's example.
