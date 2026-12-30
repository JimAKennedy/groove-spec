---
class: gated
---

# Passages

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

Everything until now goes round for ever. A piece has parts, in an order, and an end.

## Parts, and their order

Give each part a name under `passages`, and move its statements there. Then `arrangement` lists what to play, and for how many bars:

<!-- live: verse-and-chorus -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "verse": {"statements": [
     {"play": {"lane": "kick", "pattern": {"residue": [8, [0]]}}},
     {"play": {"lane": "hat", "pattern": {"residue": [4, [0]]}}}]},
   "chorus": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "snare", "pattern": {"residue": [8, [4]]}}},
     {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]},
               "accent": {"meter": "beat"}}}]}},
 "arrangement": [
   {"passage": "verse", "bars": 4},
   {"passage": "chorus", "bars": 4},
   {"passage": "verse", "bars": 2}]}
```

Each line of the arrangement is an **entry**. The verse is written once and played twice, for as long as each entry says. Above the grid you can read which passage a
bar is in. Press Later to turn the page, and play from there.

The verse does not name the snare, so the snare is silent in it. That is not the mistake it was in chapter 1, because here another passage plays it. <!-- [verified: Conformance.AllCases] The case is arrangement-silent-lane. -->

What the passages share stays outside them: the lanes, the named patterns, and the meter.

## Every entry starts afresh

A pattern counts from the start of its entry, not of the piece. <!-- [verified: Arrangement.HitsOfAnEntry] --> So a passage always sounds the same when it comes back, whatever went before it. Here
the bell's five pulses do not fit the bar, and go out of step with it:

<!-- live: starts-again -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "bell": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "loop": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "bell", "pattern": {"residue": [5, [0]]}}}]}},
 "arrangement": [
   {"passage": "loop", "bars": 2},
   {"passage": "loop", "bars": 2}]}
```

At bar 3 the bell is back on the first beat. Make it one entry of 4 bars, and it is not.

## A meter of its own

A passage may have its own `meter`, which it uses in place of the one outside. <!-- [verified: Conformance.AllCases] The case is passage-meter-replaces-the-documents. --> One bar of 7/8 among the 4/4 trips the listener up:

<!-- live: short-bar -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/8"}}},
 "meter": "4/4",
 "passages": {
   "straight": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "hat", "pattern": {"residue": [1, [0]]},
               "accent": {"meter": "beat"}}}]},
   "trip": {
     "meter": {"groups": [2, 2, 3], "pulse": "1/8"},
     "statements": [
       {"play": {"lane": "kick", "pattern": {"cells": [4, 4, 6]}}},
       {"play": {"lane": "hat", "pattern": {"residue": [1, [0]]},
                 "accent": {"meter": "beat"}}}]}},
 "arrangement": [
   {"passage": "straight", "bars": 3},
   {"passage": "trip", "bars": 1},
   {"passage": "straight", "bars": 3},
   {"passage": "trip", "bars": 1}]}
```

Both passages say `beat`, and each means the beats of its own meter. The bars of an entry are those of its passage's meter too.

## Lengths that are not bars

A part need not end on a barline. Give its `length` in whole notes, as a fraction, in place of `bars`. <!-- [verified: Conformance.AllCases] The case is entry-length. --> Here a fill lasts half a bar, so the groove comes back
half a bar sooner than you expect. The key came with version 8 of the language, so write `"schemaVersion": 8`:

<!-- live: half-a-bar -->
```json
{"schemaVersion": 8,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "snare", "pattern": {"residue": [8, [4]]}}}]},
   "fill": {"statements": [
     {"play": {"lane": "toms", "pattern": {"cells": [3, 3, 2]}}}]}},
 "arrangement": [
   {"passage": "groove", "bars": 2},
   {"passage": "fill", "length": "1/2"},
   {"passage": "groove", "bars": 2}]}
```

The grid draws every bar equally wide. Count the pulses in bar 3: there are eight, and not sixteen.

In 4/4 a whole note is one bar, so `"1/2"` is half a bar and `"13/2"` is six and a half. It is always a fraction, even for a whole number: `"6/1"` and not `6`. A length needs no meter, so it also
serves a piece that has none.

Sometimes a length really is a lane's own: once through its pattern, say, however long that is. Then count its pulses, and say whose they are. `{"passage": "A", "pulses": 40, "of": "bell"}` is forty of the
bell's pulses. <!-- [verified: Conformance.AllCases] The case is arrangement-pulses-of-another-lane. -->

## When it is wrong

An entry must end where every lane it plays has a pulse to end on. <!-- [verified: Arrangement.RefusalsSayWhere] --> Here the hat counts in eighths, and the entry stops halfway through one:

<!-- live: half-a-pulse refused -->
```json
{"schemaVersion": 8,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/8"}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "kick", "pattern": {"residue": [4, [0]]}}},
     {"play": {"lane": "hat", "pattern": {"residue": [1, [0]]}}}]}},
 "arrangement": [{"passage": "A", "length": "15/16"}]}
```

The library says `the passage 'A' lasts 15/16 of a whole note, which is not a whole number of pulses of lane 'hat'`. `"7/8"` will do, or any other number of eighths.

## Try it

**One.** Bring the groove back: after the fill, play it again for 2 more bars.

<!-- exercise: bring-it-back -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "clap", "pattern": {"residue": [8, [4]]}}}]},
   "fill": {"statements": [
     {"play": {"lane": "toms", "pattern": {"euclid": [5, 8]}}}]}},
 "arrangement": [
   {"passage": "groove", "bars": 3},
   {"passage": "fill", "bars": 1}]}
```

<details>
<summary>Hint</summary>

The passage is written already. Only the arrangement needs another entry.

</details>

<details>
<summary>Answer</summary>

<!-- answer: bring-it-back -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "clap", "pattern": {"residue": [8, [4]]}}}]},
   "fill": {"statements": [
     {"play": {"lane": "toms", "pattern": {"euclid": [5, 8]}}}]}},
 "arrangement": [
   {"passage": "groove", "bars": 3},
   {"passage": "fill", "bars": 1},
   {"passage": "groove", "bars": 2}]}
```

</details>

**Two.** Put the second passage in 3/4, and leave the first as it is. Both keep their 2 bars and their accents on the beat.

<!-- exercise: into-three -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"ride": {"pulse": "1/8"}}},
 "meter": "4/4",
 "passages": {
   "four": {"statements": [
     {"play": {"lane": "ride", "pattern": {"residue": [1, [0]]},
               "accent": {"meter": "beat"}}}]},
   "three": {"statements": [
     {"play": {"lane": "ride", "pattern": {"residue": [1, [0]]},
               "accent": {"meter": "beat"}}}]}},
 "arrangement": [
   {"passage": "four", "bars": 2},
   {"passage": "three", "bars": 2}]}
```

<details>
<summary>Hint</summary>

A passage can have a `meter` beside its `statements`.

</details>

<details>
<summary>Answer</summary>

<!-- answer: into-three -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"ride": {"pulse": "1/8"}}},
 "meter": "4/4",
 "passages": {
   "four": {"statements": [
     {"play": {"lane": "ride", "pattern": {"residue": [1, [0]]},
               "accent": {"meter": "beat"}}}]},
   "three": {
     "meter": "3/4",
     "statements": [
       {"play": {"lane": "ride", "pattern": {"residue": [1, [0]]},
                 "accent": {"meter": "beat"}}}]}},
 "arrangement": [
   {"passage": "four", "bars": 2},
   {"passage": "three", "bars": 2}]}
```

The piece is shorter now: two bars of three beats, and not of four.

</details>
