---
class: gated
---

# A piece: phasing

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

The chapters before this one took the language a piece at a time. This one and the two after it each make a whole piece, about 64 bars long, the way you would make one of your own: a plan, a section at a
time, listening in between. You can read any of the three without the others.

## The plan

Two cymbals play the same pattern. One of them moves away from the other, a step at a time, until they lock in a new place. Later it goes on round, and comes home. That is the idea of Steve Reich's
*Piano Phase*, which [Cole (2010)](../references.md#ref-cole-2010) describes on pp. 86, 89 and 93. Here it has drums under it.

| Section | Bars | What happens |
|---|---|---|
| `alone` | 8 | The ride plays the pattern, and the hat joins it a hit at a time |
| `drift` | 28 | The hat moves away while the toms build |
| `locked` | 16 | The hat stays where it is, and the drums answer the two of them |
| `home` | 12 | The hat goes on round to where it began, and the drums leave |

Write down this much before the first statement. Everything after it is easier to judge, since you know what each section is for.

## One pattern to carry it

If the pattern is too even, a shift is not heard: move a stream of eighth notes by two sixteenths, and it is the same stream. So it needs gaps of different lengths. Seven hits in twelve pulses have them:

<!-- live: one-bell tempo 112 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"ref": "bell"},
             "accent": {"meter": "bar"}}}]}
```

The bar is twelve sixteenths in four groups of three, and the pattern goes across the groups. The accent is on the first pulse of the bar, so that you always know where the bar is, however far the
other cymbal has gone.

It has a name, `bell`, because the rest of the piece goes back to it.

## Alone

The listener has to know the pattern before it starts to split. So the ride has it alone for three bars, and then the hat arrives on top, hit by hit:

<!-- live: the-hat-arrives tempo 112 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"ref": "bell"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"ref": "bell"}}},
   {"process": {"type": "construction", "lane": "hat",
                "span": [2, 7]}}]}
```

From bar 8 the two play as one. Mute the ride to hear that the hat has all of it. This is the first section, and its 8 bars end just there.

## Drift

Now the hat leaves. How far should it go? The place to stop is the one that sounds best against the ride, and there are only eleven others. In the box below, the hat moves five pulses, one after
every five bars:

<!-- live: apart tempo 112 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"ref": "bell"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"ref": "bell"},
             "accent": {"fixed": [0], "steps": 12}}},
   {"process": {"type": "phase-shift-lock", "lane": "hat",
                "span": [0, 25], "offset": 5}}]}
```

The hat's accent is on its own first hit and not on the bar's, so you can hear where it has got to. Go through the grid with Later, or play it and listen for the moments of change:

- After the first step, in bar 6, the two meet on only two hits, and between them they fill every pulse. It is the busiest that they get.
- After the fifth, in bar 26, they meet on six of their seven hits. It sounds almost like the beginning, and is not.

That is a good place to stay for a while. So five it is.

Two cymbals alone for 28 bars are thin. A kick gives the ground, one hit in each bar, late in every second. The toms build meanwhile, from the first hit in bar 10 to all five in bar 22, so that the section grows as well as moves:

<!-- live: ground-and-toms tempo 112 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]},
   "ground": {"fixed": [0, 15], "steps": 24}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"ref": "bell"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"ref": "bell"},
             "accent": {"fixed": [0], "steps": 12}}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 12]},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "kick", "pattern": {"ref": "ground"}}},
   {"process": {"type": "phase-shift-lock", "lane": "hat",
                "span": [0, 25], "offset": 5}},
   {"process": {"type": "construction", "lane": "toms",
                "span": [6, 21]}}]}
```

The toms have five hits and fifteen bars to arrive in, so there is a new one after every three bars. The hat steps after every five. So they change at the same time only once, in bar 16, and the rest of the time one of them moves while the
other stays.

## Locked

The hat has arrived. The rest of the kit can now play *with* the figure that the two cymbals make, and the language can work out where that is:

<!-- live: locked tempo 112 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"},
   "block": {"pulse": "1/16"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]},
   "bell_later": {"rotate": [{"ref": "bell"}, 5]},
   "ground": {"fixed": [0, 15], "steps": 24}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"ref": "bell"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"ref": "bell_later"},
             "accent": {"fixed": [5], "steps": 12}}},
   {"play": {"lane": "toms",
             "pattern": {"intersect": [{"ref": "bell"}, {"ref": "bell_later"}]},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "block",
             "pattern": {"complement": {"union": [{"ref": "bell"}, {"euclid": [3, 12]}]}}}},
   {"play": {"lane": "kick", "pattern": {"ref": "ground"},
             "accent": {"meter": "bar"}}},
   {"process": {"type": "construction", "lane": "block",
                "span": [0, 8]}},
   {"process": {"type": "break", "lanes": ["toms", "kick"],
                "every": {"bars": 8},
                "length": {"bars": 1}}}]}
```

- `bell_later` is the bell turned by five, which is where the shift left the hat. <!-- [verified: Laws.AShiftArrivesAtRotate] --> The section can start there with no shift at all.
- The toms play `intersect`: only the hits that the cymbals share.
- The block takes `complement`: the pulses that the ride leaves empty. There are five, and `union` with three even hits takes one of them away. It arrives over the first eight bars, a hit after every two.
- Every eighth bar the toms and the kick stop, and leave the cymbals alone.

Nobody counted out where the toms play. Change the `5` in `bell_later`, and they follow the cymbals to wherever these now meet.

## Home, and a mistake

In chapter 7 an offset of 0 brought a lane home. So the last section is quickly written. Here are its cymbals:

<!-- live: home-that-stays tempo 112 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]},
   "bell_later": {"rotate": [{"ref": "bell"}, 5]}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"ref": "bell"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"ref": "bell_later"},
             "accent": {"fixed": [5], "steps": 12}}},
   {"process": {"type": "phase-shift-lock", "lane": "hat",
                "span": [0, 8], "offset": 0}}]}
```

No line is refused. Press Later as often as you like, though: the hat never moves. The accents in the grid show it, since the hat's is still on the sixth pulse in bar 9, where it was in bar 1.

`offset` is counted from the pattern *as written*. In chapter 7 that was the pattern at home. Here the hat plays `bell_later`, which is already five pulses round, and 0 means to stay there. It has five of
the twelve behind it, so it needs seven more:

<!-- live: home tempo 112 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]},
   "bell_later": {"rotate": [{"ref": "bell"}, 5]},
   "ground": {"fixed": [0, 15], "steps": 24}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"ref": "bell"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"ref": "bell_later"},
             "accent": {"fixed": [5], "steps": 12}}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 12]},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "kick", "pattern": {"ref": "ground"}}},
   {"process": {"type": "phase-shift-lock", "lane": "hat",
                "span": [0, 8], "offset": 7}},
   {"process": {"type": "reduction", "lane": "toms", "span": [0, 8]}},
   {"process": {"type": "reduction", "lane": "kick",
                "span": [8, 10]}}]}
```

By bar 9 the two are one again. Going the long way round passes through places that the drift never visited. The toms lose their hits from the last to the first, and the kick leaves after them. From bar 10 there are only the
cymbals, which play as one.

A mistake of this kind breaks no rule, and nothing will tell you of it. Look at the grid at the bar where something should have happened.

## The whole piece

Now each section becomes a passage, and the plan becomes the arrangement. In the first, the hat has no accents yet. The ride plays the same line in all four.

One word is new. A lane may say its `stratum`, which is `"low"`, `"mid"` or `"high"`. It changes no hit. It helps an engine that has no drum of that name to choose one.

<!-- live: phasing tempo 112 piece phasing -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "toms": {"pulse": "1/16", "stratum": "low"},
   "kick": {"pulse": "1/16", "stratum": "low"},
   "block": {"pulse": "1/16", "stratum": "high"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]},
   "bell_later": {"rotate": [{"ref": "bell"}, 5]},
   "ground": {"fixed": [0, 15], "steps": 24}},
 "passages": {
   "alone": {"statements": [
     {"play": {"lane": "ride", "pattern": {"ref": "bell"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "hat", "pattern": {"ref": "bell"}}},
     {"process": {"type": "construction", "lane": "hat", "span": [2, 7]}}]},
   "drift": {"statements": [
     {"play": {"lane": "ride", "pattern": {"ref": "bell"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "hat", "pattern": {"ref": "bell"}, "accent": {"fixed": [0], "steps": 12}}},
     {"play": {"lane": "toms", "pattern": {"euclid": [5, 12]}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "kick", "pattern": {"ref": "ground"}}},
     {"process": {"type": "phase-shift-lock", "lane": "hat", "span": [0, 25], "offset": 5}},
     {"process": {"type": "construction", "lane": "toms", "span": [6, 21]}}]},
   "locked": {"statements": [
     {"play": {"lane": "ride", "pattern": {"ref": "bell"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "hat", "pattern": {"ref": "bell_later"}, "accent": {"fixed": [5], "steps": 12}}},
     {"play": {"lane": "toms", "pattern": {"intersect": [{"ref": "bell"}, {"ref": "bell_later"}]},
               "accent": {"meter": "beat"}}},
     {"play": {"lane": "block",
               "pattern": {"complement": {"union": [{"ref": "bell"}, {"euclid": [3, 12]}]}}}},
     {"play": {"lane": "kick", "pattern": {"ref": "ground"}, "accent": {"meter": "bar"}}},
     {"process": {"type": "construction", "lane": "block", "span": [0, 8]}},
     {"process": {"type": "break", "lanes": ["toms", "kick"], "every": {"bars": 8},
                  "length": {"bars": 1}}}]},
   "home": {"statements": [
     {"play": {"lane": "ride", "pattern": {"ref": "bell"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "hat", "pattern": {"ref": "bell_later"}, "accent": {"fixed": [5], "steps": 12}}},
     {"play": {"lane": "toms", "pattern": {"euclid": [5, 12]}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "kick", "pattern": {"ref": "ground"}}},
     {"process": {"type": "phase-shift-lock", "lane": "hat", "span": [0, 8], "offset": 7}},
     {"process": {"type": "reduction", "lane": "toms", "span": [0, 8]}},
     {"process": {"type": "reduction", "lane": "kick", "span": [8, 10]}}]}},
 "arrangement": [
   {"passage": "alone", "bars": 8},
   {"passage": "drift", "bars": 28},
   {"passage": "locked", "bars": 16},
   {"passage": "home", "bars": 12}]}
```

Play it from the start, once, without touching anything. It lasts about a minute and three quarters. Then go to bar 36, and listen to `drift` give way to `locked`: the cymbals go on as they were, and it is the drums that change.

It is [`examples/pieces/phasing.json`](../../examples/pieces/phasing.json), if you would like it as a file.

## Try it

The hat went home by going on. Send it back the way it came: over the same eight bars, five pulses **earlier**.

<!-- exercise: home-the-short-way tempo 112 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]},
   "bell_later": {"rotate": [{"ref": "bell"}, 5]}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"ref": "bell"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"ref": "bell_later"},
             "accent": {"fixed": [5], "steps": 12}}},
   {"process": {"type": "phase-shift-lock", "lane": "hat",
                "span": [0, 8], "offset": 7}}]}
```

<details>
<summary>Hint</summary>

Only one number has to change. Earlier is a negative offset.

</details>

<details>
<summary>Answer</summary>

<!-- answer: home-the-short-way tempo 112 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [3, 3, 3, 3], "pulse": "1/16"},
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {
   "bell": {"cells": [2, 2, 1, 2, 2, 2, 1]},
   "bell_later": {"rotate": [{"ref": "bell"}, 5]}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"ref": "bell"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"ref": "bell_later"},
             "accent": {"fixed": [5], "steps": 12}}},
   {"process": {"type": "phase-shift-lock", "lane": "hat",
                "span": [0, 8], "offset": -5}}]}
```

Both end in the same place, since seven on and five back are twelve apart, one whole round. The way there is different, and so is how many steps it takes.

</details>
