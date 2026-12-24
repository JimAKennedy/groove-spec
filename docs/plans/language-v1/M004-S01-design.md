---
class: gated
---

# M004/S01 — design: lanes break off

**Slice:** `M004/S01` in `docs/plans/language-v1/ledger.md`
**Classification:** architectural. It adds a schema version, the first statement that is
not a `play`, and a lane whose hits differ from one repeat to the next.
**Review:** proposed 2026-12-24; no code is written before it is approved.

## Writing it

```json
{
  "schemaVersion": 3,
  "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "toms": {"pulse": "1/16"}}},
  "meter": "4/4",
  "statements": [
    {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
    {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
    {"process": {"type": "break", "lanes": ["toms"], "every": {"bars": 8}, "length": {"bars": 1}}}
  ]
}
```

The toms play for seven bars and are silent for the eighth, again and again. The kick is
unchanged.

- `lanes` is a list, not empty, of different declared lanes.
- `every` and `length` are each `{"bars": n}`, with *n* at least 1, and `length` is less
  than `every`. There is no other unit until something needs one.
- A process may stand wherever a `play` may: at the root, or in a passage.

## The four things to settle

**1. What bars count from: the start of whatever holds the statement.** At the root that
is the start of the spec. In a passage it is the start of the entry, each time the passage
is played, as its patterns and meter already count (§3.7).

- Played again, a passage breaks in the same places again.
- Cut short, it loses what lies past the end. A break every 8 bars never falls in an
  entry of 4 bars.

The alternative is to count through the whole arrangement, so that a break every 8 bars
falls across passages. Then a passage would sound different each time it is played, and a
performance could no longer give each passage once. It would also need a place outside
the passages to write the process.

**2. Which bar: the meter in force** where the statement stands, the passage's own or else
the document's. With none, `bars` is malformed, as it is in an arrangement.

**3. Where the break falls: at the end of each `every`.** With a break of *l* bars in
every *e*, a hit is gone when its time is at or after *e − l* bars, and before *e* bars,
into any repeat of *e*.

- It is judged by time, so an edge that falls between a lane's pulses needs no rule of
  its own and is not refused.
- A hit takes its accent with it. The pattern keeps counting through the silence and comes
  back where it would have been, not from its beginning.

**4. The order of processes on one lane is fixed, and is not the order written**, because
the order of statements means nothing (§4):

1. the pattern and its accents;
2. `construction` and `reduction` choose which hits are there (S02);
3. `phase-shift-lock` moves them (S03);
4. `break` silences what falls inside it.

So a break stays on its bars when the lane under it shifts. Several breaks on one lane
silence whatever any of them covers.

## What a performance gives

The lane as it repeats, and its breaks beside it, in whole notes:

```json
{"lanes": {"toms": {"pulse": "1/16", "period": 16, "onsets": [0, 3, 6, 9, 12], "accented": [],
                    "breaks": [{"every": "8/1", "length": "1/1"}]}}}
```

`breaks` is there only when a break names the lane, in statement order. Two functions
apply it: one says whether a given pulse of a lane sounds, and the existing one that lists
an entry's hits leaves out the silenced ones.

The alternative is to write the breaks into the onsets. This lane's period would then be
128 pulses rather than 16, too long for an engine limited to 64, although such an engine
may well be able to mute a bar. S02 could not do it at all, because a pattern that builds
up once does not repeat.

Since the result holds the pattern and not the silence, a conformance case may also state
the pulses that sound in a window of a lane, and both runners check them. Without that,
two evaluators could agree on every case and disagree on which hits are gone.

## Versions and refusals

- `process` is read from `schemaVersion` 3. In versions 1 and 2 it is still reported as
  unsupported, as `process`, or `transition` for that type.
- In version 3, `construction`, `reduction`, `phase-shift-lock`, `konnakol-transform`,
  `korvai-cadence` and `transition` are reported as unsupported by those names. A type
  that is none of these is malformed, at `type`.
- S02 and S03 add to version 3, so nothing is released until M004 is done.
- The `newer-version` cases move from version 3 to 4, as they moved from 2 to 3.

| Malformed | Reported at |
|---|---|
| A lane that is not declared, or is listed twice | that item |
| `lanes` empty | `lanes` |
| `bars` below 1, or with no meter in force | the value of `bars` |
| `length` not less than `every` | `length` |

A process does not play a lane. At the root, a lane with only a break is still an
`unconstrained lane`. In a passage, a break on a lane the passage does not play has no
effect, as an accent on a rest has none.

## Capabilities

`capabilitiesVersion` 3 adds `processes`, a list of the types an engine performs, empty
when absent:

```json
{"capabilitiesVersion": 3, "operators": ["euclid"], "processes": ["break"]}
```

An engine without `break` is told `"unsupported": "process", "name": "break"`, once for
each such statement, with its index and no `lane`, since it may name several. Refusals
stay in statement order. The period checked against `maxPeriod` is the lane's own, as if
it had no break.

## Checked by

A break on one lane of two; an accented hit inside one; a pattern whose period does not
fit the bar, across a break; a lane whose pulses miss the edges; two breaks that overlap;
a passage played twice, one cut short, and one with its own meter; a break on a lane its
passage does not play; statements in either order; each refusal and capability above; and
the README's example.

`onsets` in every version 1 and 2 case stays as it is.
