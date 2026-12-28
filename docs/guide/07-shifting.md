---
class: gated
---

# Shifting

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

Two players repeat one pattern. One of them gets a little ahead, a step at a time, and between them a third rhythm appears that neither is playing. Steve Reich's
*Piano Phase* (1967) is built on it: one player repeats a pattern, and the other moves through it for a full cycle, as [Cole (2010)](../references.md#ref-cole-2010) describes on pp. 86, 89 and 93.

## One pulse apart

A `phase-shift-lock` moves a lane against the others over a `span` of bars, and then holds it there. `offset` is how far, in the lane's own pulses:

<!-- live: one-apart -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "block": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "block", "pattern": {"euclid": [5, 16]}}},
   {"play": {"lane": "clave", "pattern": {"euclid": [5, 16]}}},
   {"process": {"type": "phase-shift-lock", "lane": "clave",
                "span": [0, 2], "offset": 1}}]}
```

For two bars they play as one. Then the clave is one pulse late, and stays so. A negative `offset` is earlier.

The lane does not slide from one place to the next, as Reich's players do. It moves in whole pulses, and only where a bar begins. <!-- [verified: Conformance.AllCases] The case is shift-by-one. -->

## Step by step

With a larger offset the steps are spread over the span. Four pulses over eight bars is one step after every two:

<!-- live: four-steps -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "block": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "block", "pattern": {"euclid": [5, 16]}}},
   {"play": {"lane": "clave", "pattern": {"euclid": [5, 16]}}},
   {"process": {"type": "phase-shift-lock", "lane": "clave",
                "span": [0, 8], "offset": 4}}]}
```

Mute one of them, and you hear that the clave plays the same thing all the time. What changes is where it stands. Once it has arrived, it is the pattern under
`rotate` by the offset. <!-- [verified: Laws.AShiftArrivesAtRotate] --> An offset of 16 would bring it round to where it began.

## There and back

`offset` is where the lane ends up, counted from the pattern as written and not from where it was. So 0 brings it home:

<!-- live: there-and-back -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "block": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "block", "pattern": {"euclid": [5, 16]}}},
   {"play": {"lane": "clave", "pattern": {"euclid": [5, 16]}}},
   {"process": {"type": "phase-shift-lock", "lane": "clave",
                "span": [0, 3], "offset": 3}},
   {"process": {"type": "phase-shift-lock", "lane": "clave",
                "span": [5, 8], "offset": 0}}]}
```

It moves for three bars, stands still for two, and is back when bar 9 begins. <!-- [verified: Conformance.AllCases] The case is shift-there-and-back. -->

## Several at once

A lane may have a build, a shift and a break together. Whatever order you write them in, they work in this one: <!-- [verified: Conformance.AllCases] The case is shift-break-and-construction. -->

1. The pattern is built up or thinned out.
2. What there is of it is shifted.
3. Breaks fall on top, and stay on their bars however far the lane has moved.

<!-- live: all-three -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "toms", "pattern": {"euclid": [4, 16]}}},
   {"process": {"type": "construction", "lane": "toms", "span": [0, 2]}},
   {"process": {"type": "phase-shift-lock", "lane": "toms",
                "span": [2, 4], "offset": 2}},
   {"process": {"type": "break", "lanes": ["toms"],
                "every": {"bars": 4}, "length": {"bars": 1}}}]}
```

Before you turn the page, work out what the toms play in each of the first eight bars. Bar 1 is silent, since nothing has been built. Bar 2 has the first two hits. In bar 3 all four are there, on the
beat with the kick. Bar 4 is the break. By bar 5 the shift is done, and the toms are halfway between the kicks, until the next break in bar 8.

The step in the middle, of one pulse, falls in bar 4 and is never heard. A break is a good place to hide a move.

## When it is wrong

Two shifts of one lane cannot overlap, for the same reason as two builds:

<!-- live: two-shifts refused -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {"clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "clave", "pattern": {"euclid": [5, 16]}}},
   {"process": {"type": "phase-shift-lock", "lane": "clave",
                "span": [0, 4], "offset": 2}},
   {"process": {"type": "phase-shift-lock", "lane": "clave",
                "span": [3, 8], "offset": 0}}]}
```

The library says `the span overlaps another of lane clave`. Start the second at 4 or later. A shift may overlap a build, as above.

## Try it

**One.** Over the first four bars, move the bell two pulses **earlier**, and leave it there.

<!-- exercise: two-earlier -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "bell": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"euclid": [7, 16]}}},
   {"play": {"lane": "bell", "pattern": {"euclid": [7, 16]}}}]}
```

<details>
<summary>Hint</summary>

Earlier is a negative offset.

</details>

<details>
<summary>Answer</summary>

<!-- answer: two-earlier -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "ride": {"pulse": "1/16"},
   "bell": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"euclid": [7, 16]}}},
   {"play": {"lane": "bell", "pattern": {"euclid": [7, 16]}}},
   {"process": {"type": "phase-shift-lock", "lane": "bell",
                "span": [0, 4], "offset": -2}}]}
```

</details>

**Two.** The shift is right. Hide its first step: silence the clave in the bar where that step comes, and in every fourth bar after it.

<!-- exercise: hide-the-step -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "block": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "block", "pattern": {"euclid": [5, 16]}}},
   {"play": {"lane": "clave", "pattern": {"euclid": [5, 16]}}},
   {"process": {"type": "phase-shift-lock", "lane": "clave",
                "span": [0, 6], "offset": 2}}]}
```

<details>
<summary>Hint</summary>

Two pulses over six bars are a step after three bars and another after six. So the first step comes as bar 4 begins, and a break takes the last bars of its cycle.

</details>

<details>
<summary>Answer</summary>

<!-- answer: hide-the-step -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "block": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "block", "pattern": {"euclid": [5, 16]}}},
   {"play": {"lane": "clave", "pattern": {"euclid": [5, 16]}}},
   {"process": {"type": "phase-shift-lock", "lane": "clave",
                "span": [0, 6], "offset": 2}},
   {"process": {"type": "break", "lanes": ["clave"],
                "every": {"bars": 4}, "length": {"bars": 1}}}]}
```

</details>
