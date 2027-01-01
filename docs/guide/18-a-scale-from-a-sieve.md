---
class: gated
---

# A scale from a sieve

**Path: Chance and sieves.** This goes beyond a fixed drum rhythm. For drums alone, go back to [chapter 1](01-a-first-rhythm.md).

A pattern says on which pulses a drum plays. Count something else with it, the keys of a piano for one, and the same pattern says which notes there are. Everything that you know about patterns then makes scales.

## From a tuned drum to a note

These are the toms of [chapter 14](14-one-drum-several-sounds.md#tune-a-drum). Their steps went up and down from the drum's own sound, whatever that was. One word is new:

<!-- live: with-an-origin builds on 14-one-drum-several-sounds/tuned -->
```json
{"schemaVersion": 6,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "toms": {"pulse": "1/16",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-5, 5]}}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "toms", "pattern": {"euclid": [3, 8]}}},
   {"pitch": {"lane": "toms", "cycle": [0, 3, -2, 0, 5]}}]}
```

The **origin** is the note that step 0 is. `C3` is the C below the middle of the piano, which is `C4`. <!-- [verified: Conformance.AllCases] The case is origin. --> So the lane plays notes now, and this page plucks them on a string of its
own. The grid shows them as a tune looks: a mark is as high as its note, and as wide as the note is long.

## A pattern can be a scale

Here is a lane that plays on every pulse and climbs. The white keys of a piano are steps 0, 2, 4, 5, 7, 9 and 11 of every twelve, and that is a `residue`:

<!-- live: white-keys -->
```json
{"schemaVersion": 6,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"residue": [1, [0]]}}},
   {"pitch": {"lane": "bass", "from": {"ref": "white"},
              "cycle": [0, 1, 2, 3, 4, 5, 6, 7]}}]}
```

`from` names the scale. The numbers of the `cycle` then no longer count steps but **members**, the notes that the scale has: 0 is the lowest at the origin or above it, 1 the next one up, and −1 the next one down. <!-- [verified: Conformance.AllCases] The case is from-of-the-design. -->
A tune written so has no wrong notes in it.

Take the 4 and the 11 out of the pattern, or move the origin to `D3`. The tune is written as it was, and its notes are others.

## A sieve

That scale is the same in every octave, since its pattern comes round every 12 steps. Nothing says that it must. This one joins every fifth step to every fourth, counted from 1:

<!-- live: sieve -->
```json
{"schemaVersion": 6,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}}}},
 "patterns": {
   "one": {"union": [{"residue": [5, [0]]}, {"residue": [4, [1]]}]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"residue": [1, [0]]}}},
   {"pitch": {"lane": "bass", "from": {"ref": "one"},
              "cycle": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]}}]}
```

Its notes are at steps 0, 1, 5, 9, 10, 13, 15, 17, 20 and 21. The two parts meet in the same way only every 20 steps, so each octave has other notes than the one below it.

A scale made of residues like these is called a **sieve**. The composer Iannis Xenakis gave his the name in the 1960s, and [Besada (2022)](../references.md#ref-besada-2022) describes in paragraph 5.8 how they work for pitches: each part is
a set that repeats at one interval, and joining them gives a stock of notes in which the repeating is hidden. You have used the same operators for drums since [chapter 2](02-patterns-from-parts.md).

## Draw from it

A sieve is more a stock than a tune. So let chance choose, as in [chapter 16](16-chance.md), and give it only the notes of the sieve to choose from:

<!-- live: drawn -->
```json
{"schemaVersion": 6,
 "seed": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}}}},
 "patterns": {
   "one": {"union": [{"residue": [5, [0]]}, {"residue": [4, [1]]}]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "pitch": "any", "from": {"ref": "one"},
            "loop": {"bars": 2}}}]}
```

`"any"` gives every member of the sieve in the lane's range the same chance. The `loop` makes a phrase of two bars out of it. Try other seeds: the tune changes, and its flavour stays, because the notes to choose from are the same.

## Lean on a chord

With `"any"`, every note is as likely as the next, and no note is home. To lean on some of them, give those more **weight**, as the sounds of a hat have it in [chapter 16](16-chance.md#choose-a-sound-by-chance). You need not do it note by note, since a pattern can say which notes you mean. This came with version 9 of the language:

<!-- live: a-chord -->
```json
{"schemaVersion": 9,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "chord": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "from": {"ref": "white"},
            "pitch": {"where": [{"weight": 6, "in": {"ref": "chord"}}],
                      "else": 1},
            "loop": {"bars": 2}}}]}
```

`where` is a list, and each item has a `weight` for the steps that are `in` its pattern. The first item that has a step gives it its weight, and `else` is for the steps that none has. <!-- [verified: Conformance.AllCases] The cases are law-pitch-where. -->
Here C, E and G are six times as likely as each other note of the scale. That is the chord of C major, and you hear the tune rest on it.

`where` adds no note to the scale. Write `1` in place of the `0` of `chord`, and no C sharp is played, since `white` has none.

Make the 6 a 1, and the chord is gone. Make it 50, and there is hardly anything else.

## Count from a note

So far 0 in a sieve was the lane's own origin. That is easy while every lane starts on a C. Give the bass an E as its origin, for the lowest string of a bass guitar, and the white keys are 0, 1, 3, 5, 7, 8 and 10 of every twelve: right, and hard to
recognise. An `origin` beside a sieve says from which note to count it instead:

<!-- live: two-lanes -->
```json
{"schemaVersion": 9,
 "seed": 1,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "flute": {"pulse": "1/8",
             "pitch": {"unit": "1/12 octave", "origin": "D5",
                       "range": [-5, 12]}},
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "E2",
                      "range": [-4, 15]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "minor": {"residue": [12, [0, 3, 7]]}},
 "statements": [
   {"play": {"lane": "flute", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "flute", "from": {"ref": "white"}, "origin": "C4",
            "pitch": {"where": [{"weight": 6, "in": {"ref": "minor"},
                                 "origin": "D4"}],
                      "else": 1},
            "loop": {"bars": 2}}},
   {"play": {"lane": "bass", "pattern": {"euclid": [3, 8]}}},
   {"law": {"lane": "bass", "from": {"ref": "white"}, "origin": "C4",
            "pitch": {"where": [{"weight": 6, "in": {"ref": "minor"},
                                 "origin": "D4"}],
                      "else": 1},
            "loop": {"bars": 2}}}]}
```

The flute starts on D and the bass on E, and both use the same two patterns. `"origin": "C4"` in the law holds for its `from`, so `white` is the white keys for both. The item of `where` has an `origin` of its own, D, and a minor chord on D is D, F
and A. <!-- [verified: Conformance.AllCases] The cases are sieve-origin. --> Only the name of the note matters here, and not its octave, because both patterns come round every 12 steps. In one that does not, it matters which D you say.

Change both `"D4"` to `"A4"`, and both lanes move to A minor together.

Name the note when a sieve stands for a scale or a chord that a musician would know by its note, or when lanes that start on different notes share it. Leave it out when the lane's own origin is the note you mean. A sieve like the one with 5 and 4 often needs
none: it has no key to be in.

A longer piece made in this way is [`examples/pieces/two-chords.json`](../../examples/pieces/two-chords.json), which moves from C major to D minor.

## Other moduli

The numbers 5 and 4 in the sieve are its **moduli**. Change them, and keep the way it is put together, and you have a relative of it. Xenakis's word for such a change was *modulation*, as Besada says in paragraph 5.14. In a tonal piece that is the word for a change of key.

Here the first bar draws from the sieve with 5 and 4, and the second from the one with 7 and 3:

<!-- live: modulated -->
```json
{"schemaVersion": 6,
 "seed": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}}}},
 "patterns": {
   "one": {"union": [{"residue": [5, [0]]}, {"residue": [4, [1]]}]},
   "two": {"union": [{"residue": [7, [0]]}, {"residue": [3, [1]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "bass", "pitch": "any",
              "from": {"ref": "one"}, "again": "repeat"}}]},
   "B": {"statements": [
     {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "bass", "pitch": "any",
              "from": {"ref": "two"}, "again": "repeat",
              "like": "A"}}]}},
 "arrangement": [
   {"passage": "A", "bars": 1},
   {"passage": "B", "bars": 1}]}
```

Look at the shape of the two bars. It is nearly the same, and three of the five notes are others. That is the work of `"like": "A"`, which makes passage B draw as A does: <!-- [verified: Conformance.AllCases] The case is law-like-of-the-design. -->
where A takes a note from high up in its scale, B takes one from high up in its own. Take the `like` out, and B is another tune altogether.

It works because the two sieves have about as many notes in the range. If one had twice as many as the other, there would be less of a likeness to hear.

## Long and short, loud and soft

A lane can also list `lengths` and `dynamics`, and then each note has one of each:

<!-- live: phrased -->
```json
{"schemaVersion": 6,
 "seed": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]},
            "lengths": ["1/8", "1/4"],
            "dynamics": ["mf", "p", "f"]}}},
 "patterns": {
   "one": {"union": [{"residue": [5, [0]]}, {"residue": [4, [1]]}]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "pitch": "any", "from": {"ref": "one"},
            "loop": {"bars": 2}}},
   {"length": {"lane": "bass", "where": [
     {"use": "1/4", "in": {"residue": [8, [0, 3, 6]]}}],
     "else": "1/8"}},
   {"dynamic": {"lane": "bass", "cycle": ["f", "p", "mf"]}}]}
```

Both work like the `voice` statement of chapter 14, with `cycle` or with `where` and `else`. The first of each list is what a note has when nothing chooses. A length is a fraction of a whole note, so `1/4` is one beat here. The
dynamics are the marks of written music, from `ppp`, the softest, to `fff`.

A lane is one line, like one string of a guitar. A note that is still sounding when the next one of its lane begins is cut off there. For two notes at once, use two lanes.

## Try it

### A relative

Both bars draw from the same sieve, and they are two tunes that have nothing to do with each other. Make the second bar the first one over again in another sieve: call it `two`, put it together as `one` is, and give it 6 in place of 5 and 3 in place of 4.

<!-- exercise: a-relative -->
```json
{"schemaVersion": 6,
 "seed": 5,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}}}},
 "patterns": {
   "one": {"union": [{"residue": [5, [0]]}, {"residue": [4, [1]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "bass", "pitch": "any",
              "from": {"ref": "one"}, "again": "repeat"}}]},
   "B": {"statements": [
     {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "bass", "pitch": "any",
              "from": {"ref": "one"}, "again": "repeat"}}]}},
 "arrangement": [
   {"passage": "A", "bars": 1},
   {"passage": "B", "bars": 1}]}
```

<details>
<summary>Hint</summary>

Three things change: a second pattern beside `one`, the `from` in passage B, and one word that says whose draws B has.

</details>

<details>
<summary>Answer</summary>

<!-- answer: a-relative -->
```json
{"schemaVersion": 6,
 "seed": 5,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}}}},
 "patterns": {
   "one": {"union": [{"residue": [5, [0]]}, {"residue": [4, [1]]}]},
   "two": {"union": [{"residue": [6, [0]]}, {"residue": [3, [1]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "bass", "pitch": "any",
              "from": {"ref": "one"}, "again": "repeat"}}]},
   "B": {"statements": [
     {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "bass", "pitch": "any",
              "from": {"ref": "two"}, "again": "repeat",
              "like": "A"}}]}},
 "arrangement": [
   {"passage": "A", "bars": 1},
   {"passage": "B", "bars": 1}]}
```

In a sieve of 6 and 3 the two parts have an order between them: the steps counted by 6 from 0, and those by 3 from 1, never meet, and the whole comes round after six steps. So this scale is the same in every octave again, which the one with 5 and 4 is not.

</details>

### Another chord

This tune leans on C major. Make it lean on G major, which is G, B and D, and leave the pattern `chord` as it is.

<!-- exercise: another-chord -->
```json
{"schemaVersion": 9,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "chord": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "from": {"ref": "white"},
            "pitch": {"where": [{"weight": 6, "in": {"ref": "chord"}}],
                      "else": 1},
            "loop": {"bars": 2}}}]}
```

<details>
<summary>Hint</summary>

The chord of G is the chord of C counted from another note.

</details>

<details>
<summary>Answer</summary>

<!-- answer: another-chord -->
```json
{"schemaVersion": 9,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "chord": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "from": {"ref": "white"},
            "pitch": {"where": [{"weight": 6, "in": {"ref": "chord"},
                                 "origin": "G3"}],
                      "else": 1},
            "loop": {"bars": 2}}}]}
```

The `origin` is in the item and not in the law. There it would move the scale as well, and `white` counted from G has an F sharp.

</details>
