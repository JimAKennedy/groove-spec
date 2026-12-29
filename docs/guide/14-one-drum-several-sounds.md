---
class: gated
---

# One drum, several sounds

**Path: One drum, several sounds.** You know the drum path. This adds a choice of sound.

A hat can be closed or open, and a set of toms is several drums under one name. So far a lane has had one sound. Now it gets more, and you say which hit has which.

If you only want to write drums, you need none of this. [Chapter 1](01-a-first-rhythm.md) is where that begins.

## Name the sounds

This is the hat from [chapter 5](05-breaks.md), which rests for a bar in every four. One thing is new: the lane lists its **voices**.

<!-- live: named builds on 05-breaks/hat-rests -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"process": {"type": "break", "lanes": ["hat"],
                "every": {"bars": 4}, "length": {"bars": 1}}}]}
```

Play it, and nothing has changed. Every hit has the first voice in the list, which is the lane's ordinary sound. <!-- [verified: Voice.ALaneWithoutAChoiceHasItsFirst] -->
Voices need version 4 of the language, which is why the first line says so.

The names are yours. This page has a sound for `closed` and `open` because it knows them. From any others it makes sounds out of the drum of the lane, each a little higher than the last, so that you can still tell them apart.
Another engine may choose otherwise: a spec says which voice, and never how it sounds.

## Choose by position

A `voice` statement says which hits have which voice. It has a list, `where`, and an `else` for all the other hits:

<!-- live: opens -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"voice": {"lane": "hat",
              "where": [{"use": "open", "in": {"residue": [16, [14]]}}],
              "else": "closed"}}]}
```

The hat opens on the last eighth note of each bar. On the grid each mark has a letter under it, `c` or `o`.

`in` is a pattern like any other, so you can choose the open hits as you chose the hits themselves. Try `{"euclid": [3, 16]}` there. Only some of its pulses have a hat to open, and on the others nothing happens:
a `voice` never adds a hit. <!-- [verified: Conformance.AllCases] The case is voice-where-on-rests. -->

The list can hold more than one choice. They are tried in order, and a hit takes the first that has it. <!-- [verified: Conformance.AllCases] The case is voice-where-first-match. -->

## Take turns

The other way to choose is to go round a list. `cycle` gives the first hit the first voice, the second hit the second, and so on:

<!-- live: turns -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "toms": {"pulse": "1/16", "voices": ["low", "high"]}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
   {"voice": {"lane": "toms", "cycle": ["low", "low", "high"]}}]}
```

There are five hits in a bar and three turns in the cycle. The two do not fit, so the tune of the toms is three bars long, though their rhythm is one.
<!-- [verified: Conformance.AllCases] The case is voice-design-example. -->
Follow the letters along the grid, pressing Later when they run out, and see bar 4 begin as bar 1 did.

A hit that a break covers still takes its turn. <!-- [verified: Conformance.AllCases] The case is voice-cycle-under-a-break. --> So the toms come back from a break with the voices they would have had, just as their pattern
[keeps its place](05-breaks.md#the-pattern-keeps-its-place).

## Tune a drum

Some drums can be tuned, and then a name for each sound is the wrong tool. Say how far the drum can go instead, in `pitch`:

<!-- live: tuned -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "toms": {"pulse": "1/16",
            "pitch": {"unit": "1/12 octave", "range": [-5, 5]}}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "toms", "pattern": {"euclid": [3, 8]}}},
   {"pitch": {"lane": "toms", "cycle": [0, 3, -2, 0, 5]}}]}
```

- **`unit`** is the size of a step. A twelfth of an octave is a semitone, the distance from one key of a piano to the next.
- **`range`** is how far the drum goes, down and up. A step outside it is refused.
- **Step 0 is the drum's own sound,** whatever that is. A spec does not say which note it is, because only the drum knows.

The `pitch` statement is the `voice` statement with numbers for names. It takes `cycle`, or `where` and `else`, and everything above holds for it too. The grid shows the steps under the marks.

A few steps are plenty. The kick and the toms stay a drum part, and the steps give it a shape.

## A voice that is not there

A name that the lane does not list is refused, and the sentence says what to do:

<!-- live: misspelt refused -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "hat": {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"voice": {"lane": "hat",
              "where": [{"use": "opne", "in": {"residue": [16, [14]]}}],
              "else": "closed"}}]}
```

It says `not a voice of lane 'hat': take one that its voices list, or add this to them`.

## Try it

**One.** The hat opens at the start of every bar. Make it open on the eighth note after beat 2 and the one after beat 4, and nowhere else.

<!-- exercise: open-twice -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"voice": {"lane": "hat",
              "where": [{"use": "open", "in": {"residue": [16, [0]]}}],
              "else": "closed"}}]}
```

<details>
<summary>Hint</summary>

Beat 2 is pulse 4, and an eighth note is two pulses.

</details>

<details>
<summary>Answer</summary>

<!-- answer: open-twice -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"voice": {"lane": "hat",
              "where": [{"use": "open", "in": {"residue": [8, [6]]}}],
              "else": "closed"}}]}
```

Pulses 6 and 14 are eight apart, so one remainder does for both. `{"residue": [16, [6, 14]]}` sounds the same.

</details>

**Two.** Three toms play four hits in a bar. Make them come down, high, mid and low, over and over, so that no two bars in a row begin on the same drum.

<!-- exercise: coming-down -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "toms": {"pulse": "1/16", "voices": ["low", "mid", "high"]}}},
 "statements": [
   {"play": {"lane": "toms", "pattern": {"euclid": [4, 16]}}},
   {"voice": {"lane": "toms",
              "where": [{"use": "high", "in": {"residue": [16, [0]]}},
                        {"use": "mid", "in": {"residue": [16, [4]]}}],
              "else": "low"}}]}
```

<details>
<summary>Hint</summary>

What takes turns goes on counting past the end of the bar.

</details>

<details>
<summary>Answer</summary>

<!-- answer: coming-down -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "toms": {"pulse": "1/16", "voices": ["low", "mid", "high"]}}},
 "statements": [
   {"play": {"lane": "toms", "pattern": {"euclid": [4, 16]}}},
   {"voice": {"lane": "toms", "cycle": ["high", "mid", "low"]}}]}
```

Four hits against three turns: bar 1 begins high, bar 2 mid, bar 3 low, and bar 4 high again. The order of the lane's own list does not matter here.

</details>
