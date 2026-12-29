---
class: gated
---

# Repeat or redraw

**Path: Chance and sieves.** This goes beyond a fixed drum rhythm. For drums alone, go back to [chapter 1](01-a-first-rhythm.md).

A verse comes back later in the song. If chance had a hand in it, there are two things that you may want: the very same verse, or another one like it. Neither is what everyone would expect, so a spec always says which.

## The same again

This is the loop of [chapter 4](04-passages.md#every-entry-starts-afresh), which plays one passage twice. Half of the bell is now left to chance:

<!-- live: bell-again builds on 04-passages/starts-again -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "bell": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "loop": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "bell", "pattern": {"residue": [5, [0]]}}},
     {"law": {"lane": "bell", "keep": "1/2", "again": "repeat"}}]}},
 "arrangement": [
   {"passage": "loop", "bars": 2},
   {"passage": "loop", "bars": 2}]}
```

Bars 3 and 4 are bars 1 and 2 over again. `"again": "repeat"` says so: whenever the passage plays, its draws are the same.

The word is asked for. Without it the library does not guess:

<!-- live: which-one refused -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {"backbeat": {"residue": [8, [4]]}},
 "passages": {
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"cells": [6, 4, 6]}}},
     {"play": {"lane": "snare", "pattern": {"residue": [1, [0]]},
               "accent": {"ref": "backbeat"}}},
     {"law": {"lane": "snare", "keep": "1/3",
              "in": {"complement": {"ref": "backbeat"}}}}]}},
 "arrangement": [
   {"passage": "groove", "bars": 1},
   {"passage": "groove", "bars": 1}]}
```

It answers `a law in a passage says what happens when the passage plays again: "again": "repeat" plays the same each time, and "again": "redraw" draws anew each time`.

## Both, side by side

Here is a passage of one bar, played twice. So bar 1 is its first playing and bar 2 its second. With `repeat` they are the same:

<!-- live: same-twice -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {"backbeat": {"residue": [8, [4]]}},
 "passages": {
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"cells": [6, 4, 6]}}},
     {"play": {"lane": "snare", "pattern": {"residue": [1, [0]]},
               "accent": {"ref": "backbeat"}}},
     {"law": {"lane": "snare", "keep": "1/3",
              "in": {"complement": {"ref": "backbeat"}},
              "again": "repeat"}}]}},
 "arrangement": [
   {"passage": "groove", "bars": 1},
   {"passage": "groove", "bars": 1}]}
```

With `redraw` they are not:

<!-- live: new-each-time -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {"backbeat": {"residue": [8, [4]]}},
 "passages": {
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"cells": [6, 4, 6]}}},
     {"play": {"lane": "snare", "pattern": {"residue": [1, [0]]},
               "accent": {"ref": "backbeat"}}},
     {"law": {"lane": "snare", "keep": "1/3",
              "in": {"complement": {"ref": "backbeat"}},
              "again": "redraw"}}]}},
 "arrangement": [
   {"passage": "groove", "bars": 1},
   {"passage": "groove", "bars": 1}]}
```

Compare the snare in the two bars of each. Then compare the first bars with each other: they are alike. The first time a passage plays there is nothing to draw again, so the two words
differ only from the second time on. <!-- [verified: Laws.ARepeatIsTheSameAndARedrawStartsTheSame] -->

A redraw is still no surprise. Play the second box again, and its second bar is the one that you heard. <!-- [verified: Conformance.AllCases] The case is law-redraw. --> The new draw comes from the seed and from how many times the
passage has played before. What comes between does not count, so you can put another passage in the middle and both playings stay as they are.
<!-- [verified: Conformance.AllCases] The case is law-redraw-another-passage-between. -->

## Something to hold on to

Draws that never come round are hard to follow. Ears look for a pattern, and here there is none to find. `loop` draws a few bars and plays those round and round, for as long as the passage lasts:

<!-- live: one-bar-round -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {"backbeat": {"residue": [8, [4]]}},
 "passages": {
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"cells": [6, 4, 6]}}},
     {"play": {"lane": "snare", "pattern": {"residue": [1, [0]]},
               "accent": {"ref": "backbeat"}}},
     {"law": {"lane": "snare", "keep": "1/3",
              "in": {"complement": {"ref": "backbeat"}},
              "loop": {"bars": 1},
              "again": "redraw"}}]}},
 "arrangement": [
   {"passage": "groove", "bars": 4},
   {"passage": "groove", "bars": 4}]}
```

One bar is drawn, and heard four times. Then the passage plays again, and another bar is drawn and heard four times. This is much closer to how a drummer thinks: settle on something, stay with it, and change it when the section
changes.

Take the `loop` out, and all eight bars are different.

`loop` is about the bars within one playing, and `again` about one playing and the next. Neither knows of the other, and all four ways of putting them together make sense.

## Who decides what

| Word | It decides | Change it, and |
|---|---|---|
| `keep` | how many hits there are | hits come or go, and the rest stay where they are |
| `seed` | which hits those are | everything that is drawn is drawn anew |
| `loop` | after how many bars the draws come round within a playing | the first bars stay, up to the shorter of the two loops |
| `again` | whether the next playing has the same draws | the first playing stays, and the later ones change |

`again` and `loop` stand in each law, so one lane can do one thing and its neighbour another. The seed is one for the whole piece.

Outside a passage nothing plays again, so a law there has no `again`. It may have a `loop`.

## Try it

This groove plays twice, and every bar of it is different. Let it settle: one bar of snare that goes round for the whole passage, and another one when the passage comes back.

<!-- exercise: settle -->
```json
{"schemaVersion": 5,
 "seed": 11,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {"backbeat": {"residue": [8, [4]]}},
 "passages": {
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"cells": [6, 4, 6]}}},
     {"play": {"lane": "snare", "pattern": {"residue": [1, [0]]},
               "accent": {"ref": "backbeat"}}},
     {"law": {"lane": "snare", "keep": "1/3",
              "in": {"complement": {"ref": "backbeat"}},
              "again": "repeat"}}]}},
 "arrangement": [
   {"passage": "groove", "bars": 4},
   {"passage": "groove", "bars": 4}]}
```

<details>
<summary>Hint</summary>

It takes one word that is not there, and another in place of one that is.

</details>

<details>
<summary>Answer</summary>

<!-- answer: settle -->
```json
{"schemaVersion": 5,
 "seed": 11,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {"backbeat": {"residue": [8, [4]]}},
 "passages": {
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"cells": [6, 4, 6]}}},
     {"play": {"lane": "snare", "pattern": {"residue": [1, [0]]},
               "accent": {"ref": "backbeat"}}},
     {"law": {"lane": "snare", "keep": "1/3",
              "in": {"complement": {"ref": "backbeat"}},
              "loop": {"bars": 1},
              "again": "redraw"}}]}},
 "arrangement": [
   {"passage": "groove", "bars": 4},
   {"passage": "groove", "bars": 4}]}
```

With `loop` alone you would hear one bar eight times. With `redraw` alone, eight bars that never settle.

</details>
