---
class: gated
---

# A first rhythm

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

A groove spec is a text that says what each drum plays. This is one, for a single kick drum:

<!-- live: one-kick -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}
```

It has three parts:

- `schemaVersion` says which version of the language it is written in.
- `ensemble` lists the drums. The language calls each one a **lane**.
- `statements` says what the lanes do. Each `play` gives one lane its **pattern**.

If you are reading this in the guide, the box is live: press play, change a number, and listen again. The rhythm goes round for ever.

## A lane counts in pulses

The lane says `"pulse": "1/16"`: its smallest step is a sixteenth note. Every hit falls on one of those steps, and never between two.
Pulses are counted from 0, so the first is pulse 0.

## A pattern spreads its hits evenly

`{"euclid": [4, 16]}` means 4 hits in 16 pulses, spread as evenly as they can be, with one on pulse 0. Sixteen divides by four, so the kick
lands on pulses 0, 4, 8 and 12. After 16 pulses the pattern starts again. <!-- [verified: Euclid.MatchesTableTo64] -->

It gets interesting when the numbers do not divide. Three hits in eight pulses cannot be evenly spaced, and what comes out is
the Cuban *tresillo*, which [Toussaint (2005)](../references.md#ref-toussaint-2005) calls one of the most famous rhythms on the planet:

<!-- live: three-in-eight -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "clave", "pattern": {"euclid": [3, 8]}}}]}
```

Try 5 in 8, and then 5 in 16. The two numbers are the whole pattern.

## More than one drum

Name another lane, and give it a `play` of its own. A lane that is listed and never told what to play is refused, because
nothing says whether it should be silent. <!-- [verified: Reserved.UnconstrainedLane] -->

<!-- live: kick-and-hat -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/8"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [3, 8]}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [1, 1]}}}]}
```

Each lane has its own pulse. <!-- [verified: Pulse.PerLane] --> The hat counts in eighth notes here, and one hit in every one pulse is a steady stream of them. The kick
counts in sixteenths, and goes round every eight of them. Neither has to know about the other.

## When it is wrong

A mistake is answered with a place and a sentence. This spec asks for more hits than there are pulses to put them on:

<!-- live: too-many refused -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [17, 16]}}}]}
```

The library says `euclid: more hits than steps`, and points at the pattern. Change the 17 to 7, and it plays.

## Try it

The kick below is right. Make the hat play twice as many hits as it does now, still evenly spaced.

<!-- exercise: twice-the-hats -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [4, 16]}}}]}
```

<details>
<summary>Hint</summary>

The first number in `euclid` is how many hits there are.

</details>

<details>
<summary>Answer</summary>

<!-- answer: twice-the-hats -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}}]}
```

There is more than one way to write it. `{"euclid": [1, 2]}` sounds the same, and is just as right.

</details>
