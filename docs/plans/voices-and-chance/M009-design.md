---
class: gated
---

# M009 — design: chance that is the same everywhere

**Slices:** `M009/S01` to `M009/S03` in `docs/plans/voices-and-chance/ledger.md`
**Classification:** architectural. It adds a schema version, the first statement whose result is drawn, a generator that every
engine must have alike, and lanes that never repeat.
**Review:** approved 2026-12-26, with `in` added at the owner's choice. See `M009-decisions.md`.

One design covers the three slices, since what a draw depends on, what it changes and when it is made again are one question.

## Writing it

```json
{"schemaVersion": 5, "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat":  {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}},
     {"law": {"lane": "hat", "keep": "3/4", "loop": {"bars": 2}, "again": "redraw"}},
     {"law": {"lane": "hat", "voice": {"closed": 7, "open": 1}, "again": "repeat"}}]}},
 "arrangement": [{"passage": "A", "bars": 4}, {"passage": "A", "bars": 4}]}
```

The hat has sixteen places in a bar, and about three in four of them sound. Two bars are drawn and played round. The second time
the passage plays, two others are drawn. With seed 7 the hat plays this, from the prototype:

| | Bars 1 and 3 | Bars 2 and 4 |
|---|---|---|
| First playing | `xxxx..xx..xx.xxx` | `x...xx..xx.x..x.` |
| Second, with `redraw` | `.xxxxxx....x.xx.` | `.xxxx.x..xxxxxxx` |
| Second, with `repeat` | `xxxx..xx..xx.xxx` | `x...xx..xx.x..x.` |

- **`seed`** is an integer from 0 to 9007199254740991, the greatest that every JSON tool holds exactly. It must be there when the document
  has a law. Without a law it is allowed and does nothing.
- **A `law`** names a lane and has exactly one of these:
  - `keep`, a chance from `"0/1"` to `"1/1"`, written `p/q`: how likely each hit is to sound;
  - `voice`, a whole-number weight for each voice that may come: `{"closed": 7, "open": 1}`;
  - `pitch`, the same for steps, written as JSON keys must be: `{"0": 5, "3": 1, "-2": 1}`.
- A weight may be 0, and at least one is not. A voice or step that is left out has none. `q`, and the sum of the weights, are at most 2147483647.
- **`in`** goes with `keep` alone, and is a pattern or a level of the meter, as it is for a voice. The law then concerns only the hits in it, and the others
  always sound. So a snare has its backbeat and its unlikely ghost notes on one lane:

  ```json
  {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]}}}
  {"law": {"lane": "snare", "keep": "1/4", "in": {"complement": {"residue": [8, [4]]}}}}
  ```

- **`loop`** gives a length in bars, which is drawn once and played round. It needs a meter. Without it the draw goes on
  for as long as the passage does.
- **`again`** is `repeat` or `redraw`. Every law in a passage has it, and at the root it is refused.
- A lane has at most one law of each of the three kinds, or one in each passage. It cannot have a `voice` statement and a law for its
  voices together, nor both for `pitch`.

## The things to settle

**1. A law chooses among the hits of the pattern and never adds one.** `play` still says where hits may fall. A hit that is not kept
is silent, and its accent and voice go with it. A lane with a law and no `play` is still an `unconstrained lane`.

**2. The draw belongs to the pulse and not to the hit.** Pulse 20 of the lane has one draw, whatever the pattern has elsewhere. So:

- raising `keep` with the same seed only adds hits, and those that were there stay. Turning it down only takes some away;
- changing the pattern in one place changes nothing in another;
- whether a pulse sounds is found at once, without playing what came before.

**3. Laws act on the pattern, before every process.** The order in §3.4 becomes: the pattern and its accents, then its laws, then
constructions and reductions, then shifts, and breaks last. So:

- a break silences without disturbing the draws beneath it;
- a construction counts the hits as written, and a hit sounds when it has come *and* is kept;
- a shift carries each draw with its hit, as it does the accent and the voice;
- a hit that is not kept still takes its turn in a `cycle`;
- `in` is asked about the pulse of the pattern, so what it names moves with the hits, and its period counts in the lane's as that of a voice's `in` does.

Each is what a voice does already, for the reason it does: position alone decides.

**4. The first playing is the same with `repeat` as with `redraw`.** So trying `redraw` on a piece you like keeps what you have heard, and
changes only the playings after it. A redraw counts how many entries before this one play the *same* passage. Adding another passage
changes nothing.

**5. A name is part of the draw.** The draw depends on the seed, the passage's name, the lane's name and the kind of law. So two lanes differ
under one seed, and the order they are written in means nothing, as everywhere in the language. The cost is that renaming a lane or a
passage draws it anew. The other choice, counting lanes, would make adding a lane at the top change those below.

**6. An engine whose piece starts over** plays the same piece again. The count of playings does not go on from one time through to the next.

## The generator

Two published algorithms, each a few lines, with no licence to carry. All arithmetic is on whole numbers modulo 2^64.

- **`S(k, i)`** is output *i*, from 0, of SplitMix64 started from *k*. With *z* = *k* + (*i* + 1) · `9E3779B97F4A7C15`: *z* becomes
  (*z* xor *z* >> 30) · `BF58476D1CE4E5B9`, then (*z* xor *z* >> 27) · `94D049BB133111EB`, and the output is *z* xor *z* >> 31. It gives any
  output at once, without those before it.
- **The key of a law** is the 64-bit FNV-1a hash of these bytes: the seed as eight, lowest first; the passage's name, which is empty at the root; a
  zero; the lane's name; a zero; and `keep`, `voice` or `pitch`.
- **A draw** at pulse *n* in playing *r* is `S(S(key, r), n)`. *r* counts from 0, and is always 0 with `repeat` and at the root. With a loop of *L* pulses, *n* is
  first taken modulo *L*. A pulse before 0, which a shift can reach, is counted modulo 2^64.
- **A choice among *w*** is ⌊*u* · *w* / 2^32⌋, where *u* is the upper 32 bits of the draw. Every product fits 63 bits.
- **`keep` `p/q`**: the hit is kept when the choice among *q* is less than *p*. `"6/8"` and `"3/4"` keep the same hits.
- **Weights**: the choice among their sum falls on the first voice whose weight, added to those before it, is greater. Voices go in the order the lane
  names them, and steps from the lowest up. So the order in which weights are written means nothing.

**Tried in a prototype on 2026-12-26, outside this repository.** It gives the published outputs of both algorithms. Over 192,000 draws each,
`1/2`, `3/4`, `1/16` and `1/1000` kept 0.5015, 0.7505, 0.0629 and 0.00104 of the hits, each within 1.3 standard deviations. Draws at the next
pulse, the next seed, another lane, kind, passage or playing agreed as often as unrelated ones do. None of this makes it fit for
secrets, which it is not for.

**The choices I left:** a cryptographic hash, SipHash, is slower and longer to write, and gives music nothing. A counter-based generator such as Philox is
made for this and needs more state and more code. A language's own `random` differs from one to the next.

## What a performance gives

A lane's hits are given as if there were no law, as they are for breaks and constructions, with the laws beside them:

```json
{"hat": {"pulse": "1/16", "period": 16, "onsets": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15], "accented": [],
         "laws": [{"keep": "3/4", "loop": 32, "again": "redraw", "key": "d9a5a5a544d0b67d"},
                  {"voice": {"closed": 7, "open": 1}, "again": "repeat", "key": "d21bbfe4eae0e3d6"}]}}
```

- **This is how a lane that never repeats is described**: a pattern with a period, and a rule for what is drawn at each pulse. The result stays
  small however long the piece is, and playback can start anywhere.
- `key` is the law's key as 16 hexadecimal digits, so an engine that reads the result need only have `S`.
  `loop` is in the lane's own pulses. A law with `in` gives there the onsets it concerns.
- Each entry of the arrangement gains `playing`, how many times its passage has played before, only where some law redraws in that passage.
- A lane with no law has no new field.
- In C++, `hitAt`, `heard`, `sounds` take the playing as a last argument, 0 unless given, and still allocate nothing. `hitsOf` takes it from the entry.

## Versions and refusals

Everything here is read from `schemaVersion` 5. Below it `law` stays reserved and is unsupported by name, as today. The `newer-version` cases
move from 5 to 6.

| Malformed | Reported at |
|---|---|
| A law and no `seed` in the document | the law; the sentence says to add a `seed` |
| `again` missing in a passage | the law; the sentence names `repeat` and `redraw` and says what each does |
| `again` at the root, or another word | `again` |
| None, or more than one, of `keep`, `voice` and `pitch`, or `in` without `keep` | the law |
| A chance not written `p/q`, above 1, or with `q` 0 or too great | `keep` |
| Weights that are not whole numbers, negative, all 0, or with too great a sum | that weight, or `voice` or `pitch` |
| A voice the lane does not have, or a step outside its range | that weight |
| `loop` where no meter is in force | `bars` |
| A second law of one kind for a lane, or a law for voices beside a `voice` statement | the later statement |

A `loop` that is not a whole number of the lane's pulses is `invalid-argument`, at `loop`, since it is found when the meter is evaluated.

## Capabilities

`capabilitiesVersion` 5 adds one member, `laws`: a list of the kinds the engine performs, among `keep`, `voice` and `pitch`, and none when absent.
The refusal is `law`, with the kind as its name. An engine that performs a kind performs it with `in`, `loop` and `again`. Operators in an `in` count as those of a voice's do. A law for voices also needs
`maxVoices`, and one for steps `pitch`, as the statements do. The period checked is that of the pattern.

## The programs

- `--seed N` on `groovespec show`, `json` and `check`, and on `midi-engine`, plays the document as if its `seed` were N. A document with a law and
  no seed is refused even so, since it is the document that is wrong.
- `groovespec show` draws what sounds, through the same question an engine asks. `needs` asks for `laws`.
- `midi-engine` performs all three kinds.

## The language design

§1 says that laws are tested over many seeds alone. It will say that cases state exact draws, and that tests over many seeds then check that the
law is followed. Those tests use fixed seeds, so they cannot fail by chance. The first open question of §10, on probability, is answered.

## How the slices divide it

- **S01:** version 5, `seed`, the generator, `keep` and `in` at the root, `laws` in capabilities, `--seed`. A `law` in a passage stays unsupported until S03.
- **S02:** weights over voices and steps, at the root.
- **S03:** laws in passages, `again`, `loop`, `playing`, the README, and the demo as MIDI.

Nothing is released until all three are done, so no released reader sees a half of it.

## Checked by

The generator against published outputs; an `in` that is a pattern, a level, one that holds no hit and one that holds all; `keep` of `0/1` and `1/1`; `6/8` against `3/4`; the same hits kept as `keep` rises; draws far from the start; each
law under a break, a construction, a shift each way and all together; a cycle beside `keep`; a weight of 0; weights written in another order; a law
added to one lane, and none of another's draws changed; the demo with each `again`; an entry of another passage put between; a loop longer than the entry, and one that does not
divide the pattern; each refusal above; tests over many seeds for each kind; and random specs with laws in both evaluators.
