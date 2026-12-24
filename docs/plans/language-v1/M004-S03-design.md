---
class: gated
---

# M004/S03 — design: one lane moves against another

**Slice:** `M004/S03` in `docs/plans/language-v1/ledger.md`
**Classification:** architectural. A lane's hits move in time, and three kinds of process
meet on one lane.
**Review:** approved 2026-12-24. See `M004-decisions.md`.

## Writing it

```json
{"process": {"type": "phase-shift-lock", "lane": "cym_b", "span": [8, 24], "offset": 1}}
```

- `span` is as in S02.
- `offset` is where the lane ends up, in its own pulses from its pattern as written. As
  in `rotate`, positive is later and negative is earlier. It may be 0, which brings a
  shifted lane back. The July name was `targetOffsetSteps`; the language says pulses, and
  `steps` already means something else.

## What it means

**The lane moves in whole pulses, at the start of a bar.** From an offset of *a* to one of
*b* over *B* bars, *i* bars into the span it is at *a* plus (*b − a*)·*i / B*, rounded
towards *a*. It arrives at *b* exactly when the span ends, and stays there.

- An offset of 12 over 96 bars moves one pulse every 8 bars, as *Clapping Music* does.
- An offset of 1 over 16 bars waits 16 bars and then moves once.
- Before the first shift a lane is at 0. Each later one starts from where the last ended.
  Their spans may touch and not overlap, as in S02.

A lane that slides smoothly between pulses, as in *Piano Phase*, is not covered. Its hits
would fall between pulses, which no pattern, result or conformance case can yet say.

**Accents move with the hits**, those taken from the meter too. So once it has arrived the
lane is exactly its `pattern` under `rotate` by the offset, with every accent rotated
alike. Shifting by a whole period sounds the same as not shifting, once it has arrived.

**A shift, a build and a break on one lane** follow S01's order. To know whether pulse *p*
sounds: if its time is in a break, it does not. Otherwise take the offset at that time;
the pulse sounds if the pattern has a hit that much earlier and the build has that hit at
that time. So the hits that arrive are the pattern's, wherever they have moved to, and the
break stays on its bars.

## What a performance gives

The moments at which the offset changes, in whole notes:

```json
{"shifts": [{"at": "24/1", "offset": 1}]}
```

Between them the lane holds, and before the first it is at 0. A shift of many pulses over
many bars has as many entries, so their number counts as work, and an evaluator may refuse
it by its own limit.

## Refusals and capabilities

As S02's, with `offset` malformed when it is not an integer. An engine names
`phase-shift-lock` in `processes`.

## Checked by

Offsets of 0, of one period, and negative; several pulses over a span, and more pulses
than bars; there and back; a lane whose accents come from the meter; arrival equal to
`rotate`, as a law over generated patterns; one lane with a shift, a break and a
construction; the milestone's demo; each refusal; and the README's example.
