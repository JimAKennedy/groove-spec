---
class: gated
---

# M002/S02 — design: a spec has a meter

**Slice:** `M002/S02` in `docs/plans/language-v1/ledger.md`
**Classification:** architectural. It adds a construct and a second pulse grid.
**Review:** approved 2026-12-23. See `M002-decisions.md`.

## Writing it

A version 2 document may have `meter` at its root, in one of three forms:

```json
"meter": "4/4"
"meter": {"groups": [2, 2, 3], "pulse": "1/8"}
"meter": {"pulse": "1/16", "levels": [
  {"name": "bar",  "pattern": {"residue": [16, [0]]}},
  {"name": "half", "pattern": {"residue": [8, [0]]}},
  {"name": "beat", "pattern": {"residue": [4, [0]]}}]}
```

The third is the kernel; the others stand for it:

| Written | Pulse | Levels, strongest first |
|---|---|---|
| `"4/4"` | 1/4 | `bar` every 4, `half` every 2, `beat` every 1 |
| `"3/4"` | 1/4 | `bar` every 3, `beat` every 1 |
| `"6/8"` | 1/8 | `bar` every 6, `beat` every 3 |
| `groups` | as given | `bar` every sum of the groups, `beat` at `cells` of the groups |

Any other string is malformed. Every other signature can be written with `groups`:
5/4 as `[3, 2]` or `[2, 3]` in 1/4, which also says which 5/4 it is.

- Level names follow the lane-name rule and are unique in a meter. A repeated name is
  malformed, at the second level.
- A level's pattern may be any expression, `ref` included, counted in the meter's pulse.
- **`bar` is required**, else the meter is malformed, at `levels`. Its pattern must be
  one onset at pulse 0 of its shortest period, which is the bar's length; anything
  else is `invalid-argument` at that pattern. A level above `bar` is hypermeter. Bars of
  unequal length are one longer bar, with a level for the unequal parts.
- `groups` is a list of positive integers and not empty; it is malformed otherwise.

## What it means

A pulse's **metric weight** is the number of levels that contain it. In 4/4 beat 1 has
3, beat 3 has 2, and beats 2 and 4 have 1. A time between the meter's pulses has
weight 0.

**A meter accents nothing.** A lane opts in by naming a level where an accent pattern
could stand:

```json
"accent": [{"meter": "bar"}, {"meter": "half"}]
```

- `{"meter": …}` is a whole entry of `accent`, or the whole `accent`. It is not a
  pattern and cannot stand inside one.
- A level holds a hit when the hit's time in whole notes is one of the level's times.
  So a lane of any pulse can use any meter, and a hit between the meter's pulses is in
  no level.
- In the lane's pulse the level has a period of its own: the fewest lane pulses that
  last a whole number of the level's periods. That enters the lane's lcm.
- A level the meter does not have, or no meter at all, is `unknown-name` with the
  level's name, at the entry.

## Evaluation order and capabilities

The meter is evaluated first, its levels in order, each located at
`/meter/levels/<i>/pattern`. For `groups` and the strings nothing can fail but an
evaluator's own limit, located at `/meter`.

A meter needs no capability of an engine. A lane that names levels needs `accent` and
`accentLevels` like any other, and the period its accents give it; the operators inside
a level are not counted, since the engine performs the hits and not the meter.

## What a performance gives

The meter, when there is one: its pulse, its bar's length, its period, which is the lcm
of its levels', and the weight of each pulse in that period. In a case this is an
optional `meter` beside `lanes`:

```json
"meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}
```

`bar` is in meter pulses, and the period is the number of weights. A result with a meter
fails a case that leaves it out. Lanes are the same with a meter as without one unless
they name its levels.

## Checked by

One case for each short form and for `groups`; the kernel form of 4/4 in 1/16; a
hypermeter level; a meter with no opt-in beside the same document without one; the demo
accents on beats 1 and 3; a triplet lane under 4/4; a lane with hits between the meter's
pulses; 7/8 as 2+2+3; and each refusal above.
