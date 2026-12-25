---
class: gated
---

# Building and thinning

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

A break is there or it is not. This chapter brings a part in one hit at a time, and takes it away the same way.

## One hit after another

A `construction` lets the hits of a lane arrive one by one. `span` says after how many bars it starts, and after how many it is done:

<!-- live: toms-arrive -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
   {"process": {"type": "construction", "lane": "toms", "span": [0, 5]}}]}
```

The toms have five hits and the span is five bars, so there is one more after each bar. Bar 1 has none, bar 2 has the first, and from bar 6 all five are there and
stay. They arrive in the order they are played, earliest first. <!-- [verified: Conformance.AllCases] The case is construction-hits-written-out-of-order. -->

A span counts the bars that have passed, and starts from 0. The bars on the grid are numbered from 1. So a span of `[0, 5]` is over when bar 6 begins.

## Slower, or faster

The number of hits and the number of bars need not agree. The hits are then spread as evenly over the span as whole bars allow: <!-- [verified: Conformance.AllCases] The cases are construction-five-over-eight and construction-more-hits-than-bars. -->

- With `[0, 8]`, the five hits arrive after bars 2, 4, 5, 7 and 8.
- With `[0, 2]`, two arrive after the first bar and the other three after the second.
- With `[4, 9]`, the same steps come four bars later.

Try each of them in the box above, and press Later to see where the hits come.

## Taking it away

A `reduction` is the same thing backwards. The lane starts whole, and the last hit to come is the first to go. <!-- [verified: Laws.ReductionIsConstructionBackwards] -->

<!-- live: hat-goes -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}},
   {"process": {"type": "reduction", "lane": "hat", "span": [0, 4]}}]}
```

After four bars the hat is gone, and it does not come back. This is a loop with a beginning, and most processes are of more use in a passage, which ends.

What counts is the pattern as you wrote it. `{"euclid": [8, 16]}` has eight hits to lose, and `{"residue": [2, [0]]}`, which sounds the same, has only one: it goes all at once. <!-- [verified: Conformance.AllCases] The case is construction-counts-the-pattern-as-written. -->
Put it in the box and see. To make more steps, write the pattern longer.

## In, and out again

A lane can have several, one after another. Here a passage brings the toms in over four bars, holds them for two, and thins them out over the last two:

<!-- live: swell -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "passages": {
   "plain": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]},
   "swell": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "toms", "pattern": {"euclid": [7, 16]}}},
     {"process": {"type": "construction", "lane": "toms", "span": [0, 4]}},
     {"process": {"type": "reduction", "lane": "toms", "span": [6, 8]}}]}},
 "arrangement": [
   {"passage": "plain", "bars": 2},
   {"passage": "swell", "bars": 8},
   {"passage": "plain", "bars": 2}]}
```

As with breaks, the bars count from the start of the entry.

## When it is wrong

Two of them cannot work on one lane at the same time, because nothing would say which of them decides:

<!-- live: both-at-once refused -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {"toms": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "toms", "pattern": {"euclid": [7, 16]}}},
   {"process": {"type": "construction", "lane": "toms", "span": [0, 6]}},
   {"process": {"type": "reduction", "lane": "toms", "span": [4, 8]}}]}
```

The library says `the span overlaps another of lane toms`. One may start where the other ends: `[0, 4]` and `[4, 8]` are right.

## Try it

The hat is there from the start. Let it arrive hit by hit, beginning after bar 2 and whole by the end of bar 6.

<!-- exercise: late-hat -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}}]}
```

<details>
<summary>Hint</summary>

It needs one more statement, a `construction`. Its span is in bars that have passed.

</details>

<details>
<summary>Answer</summary>

<!-- answer: late-hat -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}},
   {"process": {"type": "construction", "lane": "hat", "span": [2, 6]}}]}
```

Eight hits over four bars are two more after each. The first two are heard in bar 4, and all eight from bar 7.

</details>
