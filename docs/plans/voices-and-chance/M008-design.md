---
class: gated
---

# M008 — design: one drum, several sounds

**Slices:** `M008/S01` to `M008/S04` in `docs/plans/voices-and-chance/ledger.md`
**Classification:** architectural. It adds a schema version, two statements that are neither `play` nor `process`,
and something new to say of a hit.
**Review:** approved 2026-12-25, and how the first voice is guessed changed by the owner 2026-12-26. See `M008-decisions.md`.

One design covers the four slices, since how a voice is chosen, how a drum is tuned and how an engine plays both are one
question.

## Writing it

```json
{"schemaVersion": 4,
 "title": "Open hat and two toms",
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat":  {"pulse": "1/16", "voices": ["closed", "open"]},
   "toms": {"pulse": "1/16", "voices": ["low", "high"]},
   "bass": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "range": [-3, 3]}, "comment": "a tuned 808"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}},
   {"voice": {"lane": "hat", "where": [{"use": "open", "in": {"residue": [16, [14]]}}], "else": "closed"}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
   {"voice": {"lane": "toms", "cycle": ["low", "low", "high"]}},
   {"play": {"lane": "bass", "pattern": {"euclid": [3, 8]}}},
   {"pitch": {"lane": "bass", "cycle": [0, 0, 3, -2]}}]}
```

The kick is written as it always was. The hat opens on the last eighth of each bar. Every third hit of the toms is
high. The bass drum is tuned round four steps.

- **`voices`** on a lane is a list, not empty, of different names, formed as lane names are.
- **`pitch`** on a lane has a `unit`, a fraction of an octave, and a `range` of two integers that holds 0. Step 0 is the drum's
  own sound. A lane may have both.
- **A `voice` statement** names a lane with `voices`, and has either `cycle`, or `where` and `else`. **A `pitch` statement**
  is the same with steps in place of names. A lane has at most one of each, or one in each passage.
- **`title`** may stand at the root, and **`comment`** at the root, in a lane and in a passage. Each is text, and has no part in
  what is played. It is `comment` and not `notes`, which would be taken for music.

## The things to settle

**1. A lane that nothing chooses for plays its first voice, and step 0.** So declaring voices changes no sound until a
statement uses them, and the first name is the drum's ordinary sound. The other choice was to refuse the lane, which would break
a working drum spec at the moment its owner adds a name.

This changes what the vision says of the order, low to high. A hat's ordinary sound is its closed one, and a tom's may be
the middle one. The order has no other meaning.

**2. `where` works as accents do.** Its items are tried in order, and the first whose `in` holds the hit's pulse gives the
voice. `in` is a pattern, or a level of the meter. `else` is required, so that nothing is left unsaid.

**3. `cycle` counts the hits of the pattern as written,** from the start of whatever holds the statement: hit 1 takes the first
item, and after the last comes the first again. It goes on counting from one repeat of the pattern to the next. So the toms
above, whose pattern has five hits, play:

| Pulse | 0 | 3 | 6 | 9 | 12 | 16 | 19 | 22 | 25 | 28 | 32 | 35 | 38 | 41 | 44 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| | low | low | high | low | low | high | low | low | high | low | low | high | low | low | high |

and then start again. The lane now repeats every 48 pulses, where its hits alone repeat every 16.

**4. A hit that is silenced still takes its turn.** A break, or a construction that has not reached a hit yet, does not move
the voices of the others along. So a hit's voice follows from its position alone, playback can start
anywhere, and the voices are where they were when a break ends. The other choice, counting only what sounds, would
give each hit after a break another sound than it had.

**5. A shift carries the voice with its hit,** as it does the accent. Pulse *p* at an offset of *s* has the voice of
pulse *p* − *s*, the lane repeating before pulse 0 as it does after.

**6. The lane's period takes in its choices.** For a `where` it is the lcm with each `in`, as with accents. For a `cycle` of
*c* items over a pattern of *n* hits and period *m*, it is the lcm with *m* · *c* / gcd(*n*, *c*), and with no hits a cycle adds
nothing. A construction still counts the hits of the pattern alone.

## What a performance gives

```json
{"lanes": {
  "kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": []},
  "bass": {"pulse": "1/16", "period": 32, "onsets": [0, 3, 6, 8, 11, 14, 16, 19, 22, 24, 27, 30], "accented": [],
           "pitchUnit": "1/12", "pitch": [0, 0, 3, -2, 0, 0, 3, -2, 0, 0, 3, -2]}}}
```

A lane that a choosing statement names has `voice`, a name for each hit, or `pitchUnit` and `pitch`, a step for each, and
any other lane has neither. So the result of a drum spec is what it was.

In C++, `Hits` gains the two lists, empty when unused, and `PerformedLane` the names of its voices. `heard` keeps its
meaning. A new `hitAt` answers the same question with the level, the voice and the step together, and allocates nothing.
`TimedHit` gains the same two. A caller that does not look at them is unaffected.

## Versions and refusals

- Everything here is read from `schemaVersion` 4. In versions 1 to 3 each new key is malformed, as it is today.
- The `newer-version` cases move from version 4 to 5.
- Nothing is released until the milestone is done, since S03 adds to version 4.

| Malformed | Reported at |
|---|---|
| `voices` empty, or a name twice | the list; the second of the two |
| A range that is out of order or leaves out 0, or a unit not written `p/q octave` | `range`; `unit` |
| A `voice` for a lane with no `voices`, or a `pitch` for one with no `pitch` | `lane` |
| A voice the lane does not have, or a step outside its range | that item |
| `cycle` or `where` empty | that list |
| Neither or both of `cycle` and `where`, or `where` without `else` | the value of the statement |
| A second `voice` or `pitch` for a lane in the same `statements` | the second statement |

A choosing statement does not play a lane. At the root, a lane with only that is still an `unconstrained lane`, and in a passage
it has no effect on a lane the passage does not play.

Within one `statements`, every `play` is evaluated first, as now, then each `voice` and `pitch` in statement order. A
problem in a `where` is located at that item's `in`.

## Capabilities

`capabilitiesVersion` 4 adds two members:

```json
{"capabilitiesVersion": 4, "operators": ["euclid", "residue"],
 "maxVoices": 4,
 "pitch": {"units": ["1/12 octave"], "range": [-12, 12]}}
```

- **`maxVoices`** is the most voices of one lane that the engine holds, and 1 when absent. It is compared with the voices the lane
  declares, and only where a `voice` statement names the lane. The refusal is `voices`, with `needs` and `limit`.
- **`pitch`** absent means that the engine tunes nothing. A `pitch` statement is then refused as `pitch`. An engine that has it
  refuses another unit as `pitch-unit`, by name, and a lane's range beyond its own as `pitch-range`.
- Operators in `where` count as those of an accent do.
- `groovespec needs` writes version 4 only for a spec that uses one of these, so a drum spec's declaration is what it was.

This puts the check where a drum machine needs it: four hat sounds sent to an instrument with two is a refusal that says so.

## The example engine

- `--note hat.open=46` gives a voice its note. A lane's name cannot hold a dot, so this cannot be taken for a lane.
- With no `--note`, a voice is guessed by its name where General MIDI has it, an `open` hat or a `low` tom. The first voice takes
  the note the lane would have had where its name is no such drum. For any other the program stops and says which `--note`
  it needs.
- `--tuned bass=36` puts a tuned lane on a channel of its own, where step 0 is note 36 and each semitone is the next note. The
  drum channel cannot tune, so a tuned lane without it is refused with that option named. The engine declares the unit
  `1/12 octave` alone.
- `groovespec show` adds a row under a lane that has a choice, with a letter for each voice and a key below, or the step. A
  drum lane is drawn as it was.

## Holding drums to their meaning (S01)

- **Raised versions.** The conformance run performs each case that performs once more with its version raised to 4, and
  expects the same.
- **`needs` is recorded** for every existing case before the slice changes anything, and compared after.
- **`tools/compare_random.py`** makes specs from a seed, both valid and refused, and compares the two evaluators. It prints its
  seed, runs for about half a minute, and passes over a period beyond the C++ library's own limit. Each later slice
  teaches it the constructs it adds. On 2026-12-25 a sketch of it compared 12,000 specs and found no difference in the
  language.

## Checked by

The spec above; a cycle whose length divides the pattern's hits, one that does not, and one of a pattern with no hits; a
`where` with two items that both hold a hit, and one that names a level of the meter; a cycle under a break, a construction, a
shift of each sign and all of them together; a passage played twice; a lane with voices and no choice; a lane with both voices and
steps; each refusal and capability above; and a test that the demo with its choosing statements taken out has the
same hits.
