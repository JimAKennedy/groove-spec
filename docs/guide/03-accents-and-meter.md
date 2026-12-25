---
class: gated
---

# Accents and meter

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

So far every hit has been as strong as the next. An accent makes some of them stronger, and that is most of what makes a groove lean.

## Choosing the strong hits

Give a `play` an `accent`, which is a pattern like any other. A hit that falls on one of its pulses is accented:

<!-- live: leaning-hat -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat",
             "pattern": {"residue": [1, [0]]},
             "accent": {"residue": [4, [2]]}}}]}
```

The hat plays every pulse, and leans on the third of each four. On the grid an accented hit is the taller one. Now change the 2 to a 0, and the
same sixteen hits feel quite different.

An accent never adds a hit. Where the lane is silent, an accent there does nothing. <!-- [verified: Accent.OnRestAddsNothing] -->

## Strong, and stronger

From version 2 of the language, `accent` can be a list, with the strongest first. A hit takes its level from the first pattern in the list that has
it. <!-- [verified: Accent.FirstPatternThatHoldsTheHit] -->

<!-- live: two-levels -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat",
             "pattern": {"residue": [2, [0]]},
             "accent": [{"residue": [16, [0]]}, {"residue": [4, [0]]}]}}]}
```

Pulse 0 is in both patterns, and takes level 1 from the first. Pulses 4, 8 and 12 are only in the second, and are level 2. Notice that
`schemaVersion` is 2 now: it says which version a spec needs, and with 1 the list would be refused.

## Say where the beats are

Counting pulses for each accent soon gets tiresome. A `meter` says where the strong beats are, once, for every lane:

<!-- live: four-four -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/8"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"residue": [1, [0]]},
             "accent": [{"meter": "half"}, {"meter": "beat"}]}}]}
```

`"4/4"` has three levels: `bar` is beat 1, `half` is beats 1 and 3, and `beat` is all four. A level can stand wherever an accent's pattern can. The kick and the
hat count in different pulses here, and the same meter serves both.

With a meter the grid counts bars, and draws a line on each beat. The meter does nothing else by itself: a lane that names no level sounds as if there were
none. <!-- [verified: Conformance.AllCases] The case is meter-accents-nothing. -->

## Other time signatures

`"3/4"` and `"6/8"` are written the same way, and have the levels `bar` and `beat`. For anything else, say how the beats are grouped. This is 7/8, counted 2 + 2 + 3:

<!-- live: seven-eight -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/8"},
   "bell": {"pulse": "1/8"}}},
 "meter": {"groups": [2, 2, 3], "pulse": "1/8"},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"residue": [7, [0]]}}},
   {"play": {"lane": "bell", "pattern": {"residue": [1, [0]]},
             "accent": [{"meter": "bar"}, {"meter": "beat"}]}}]}
```

Each group is a beat, so the beats are of two lengths. Change the groups to `[3, 2, 2]`, and listen to the bell lean another way over the same kick.

A lane does not have to fit the bar. Give the kick `{"residue": [4, [0]]}`: it goes round every four pulses over a bar of seven, and
starts on beat 1 only every fourth bar.

## When it is wrong

Of the meters above, only `"4/4"` has a `half`. A bar of three beats has no middle one:

<!-- live: no-half refused -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"hat": {"pulse": "1/8"}}},
 "meter": "3/4",
 "statements": [
   {"play": {"lane": "hat", "pattern": {"residue": [1, [0]]},
             "accent": {"meter": "half"}}}]}
```

The library says `the meter has no level named 'half'`. Change `half` to `beat`, or the meter to `"4/4"`.

## Try it

**One.** Give the hat its strongest accent on the first beat of each bar, and a weaker one on every other beat.

<!-- exercise: strong-first-beat -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]},
             "accent": {"meter": "beat"}}}]}
```

<details>
<summary>Hint</summary>

Two levels need a list, with the strongest first.

</details>

<details>
<summary>Answer</summary>

<!-- answer: strong-first-beat -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]},
             "accent": [{"meter": "bar"}, {"meter": "beat"}]}}]}
```

Beat 1 belongs to both levels, and takes the first.

</details>

**Two.** This is in 4/4. Make it 5/4, counted 3 + 2, with the ride accented at the start of each group. The ride itself goes on playing every quarter note.

<!-- exercise: five-four -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"ride": {"pulse": "1/4"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "ride", "pattern": {"residue": [1, [0]]},
             "accent": {"meter": "beat"}}}]}
```

<details>
<summary>Hint</summary>

Only the meter has to change. Its pulse is a quarter note.

</details>

<details>
<summary>Answer</summary>

<!-- answer: five-four -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"ride": {"pulse": "1/4"}}},
 "meter": {"groups": [3, 2], "pulse": "1/4"},
 "statements": [
   {"play": {"lane": "ride", "pattern": {"residue": [1, [0]]},
             "accent": {"meter": "beat"}}}]}
```

</details>
