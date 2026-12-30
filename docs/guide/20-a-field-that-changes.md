---
class: gated
---

# A field that changes

**Path: Chance and sieves.** This goes beyond a fixed drum rhythm. For drums alone, go back to [chapter 1](01-a-first-rhythm.md).

So far a new passage was the only way to a new sieve or another chance. This chapter changes them while a passage plays, and ends with a piece that is written as a table of how much there is to hear.

## Other moduli, from a bar on

This is the bass that draws from a sieve in [chapter 18](18-a-scale-from-a-sieve.md#draw-from-it). Its phrase is one bar now, and in bar 3 something happens to it:

<!-- live: it-turns builds on 18-a-scale-from-a-sieve/drawn -->
```json
{"schemaVersion": 7,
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
            "then": [
              {"at": 2,
               "from": {"moduli": [{"ref": "one"}, {"5": 7, "4": 3}]}}],
            "loop": {"bars": 1}}}]}
```

Two things are new:

- **`then`** is a list of changes. Each has an `at`, a number of whole bars from the start, and what holds from there on. After two bars comes bar 3.
- **`moduli`** makes a sieve out of another one. It takes the formula of `one` and puts 7 where it has 5, and 3 where it has 4. This is the second sieve of chapter 18, without writing it out again.

What happens to the notes? The draws go on as they were, because the seed and the loop did not change. A draw does not choose a note but a place in the scale: near the top, or a third of the way up. The scale is another one, so there is another note at that
place, or by chance the same one, as the second of the five is here. The tune keeps its shape and turns under your ears.

From bar 3 on the lane is what it would have been with the new scale from the beginning. <!-- [verified: Conformance.AllCases] The case is then-from-of-a-law. --> Nothing starts again there.

## The same for a rhythm

A `play` can have a `then` as well, and a sieve can be a rhythm. The wood block changes one modulus after two bars, and goes back after four:

<!-- live: the-wood-turns -->
```json
{"schemaVersion": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "block": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"}}},
 "patterns": {
   "wood": {"union": [{"residue": [8, [0, 3]]}, {"residue": [5, [1]]}]}},
 "statements": [
   {"play": {"lane": "block", "pattern": {"ref": "wood"},
             "then": [
               {"at": 2, "pattern": {"moduli": [{"ref": "wood"}, {"8": 7}]}},
               {"at": 4, "pattern": {"ref": "wood"}}]}},
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}
```

The part of the pattern that is counted by 5 goes on as it was, through all of it. Only the part that was counted by 8 is counted by 7 for two bars. So you hear half of the rhythm slide against the other half.

In bar 5 the first pattern is back, and not at its beginning. It is where it would be if it had never been away.

A modulus that the sieve does not have cannot be changed:

<!-- live: no-such-modulus refused -->
```json
{"schemaVersion": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "block": {"pulse": "1/16"}}},
 "patterns": {
   "wood": {"union": [{"residue": [8, [0, 3]]}, {"residue": [5, [1]]}]}},
 "statements": [
   {"play": {"lane": "block", "pattern": {"ref": "wood"},
             "then": [
               {"at": 2, "pattern": {"moduli": [{"ref": "wood"}, {"6": 7}]}}]}}]}
```

The answer is `moduli: no residue of the pattern has the modulus 6`.

## A chance that moves

A `keep` can go from one chance to another. `to` is where it goes, and `span` says from which bar to which:

<!-- live: filling-up -->
```json
{"schemaVersion": 7,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "rim": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "rim", "pattern": {"residue": [1, [0]]}}},
   {"law": {"lane": "rim", "keep": "1/16", "to": "1/1", "span": [0, 6],
            "loop": {"bars": 1}}}]}
```

The rim begins with one pulse in 16, about. Six bars later it plays them all, and stays there. In between the chance rises a little with every pulse.

Press Later and compare the bars. Hits are added and none is lost, since a hit that sounds at a small chance sounds at every greater one. <!-- [verified: Laws.ARisingChanceLosesNoHit] --> The `loop` makes that easy to see, because each bar has the draws of the one before.

This looks like the `construction` of [chapter 6](06-building-and-thinning.md), and there is a difference. That one brings in the hits of a pattern one by one, at a steady rate. This one brings them in where chance has them.

## A table of chances

In a longer piece each lane has its own way through the sections, here dense and there thin. That is hard to follow when it stands in many laws in many passages. A `grid` puts it in one table:

<!-- live: a-table -->
```json
{"schemaVersion": 7,
 "seed": 24,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "rim": {"pulse": "1/16"}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "rim", "pattern": {"residue": [1, [0]]}}}]}},
 "arrangement": [
   {"passage": "A", "bars": 1},
   {"passage": "A", "bars": 1},
   {"passage": "A", "bars": 1}],
 "grid": {"again": "redraw", "keep": {
   "kick": [null,   "1/2",           "1/1"],
   "rim":  ["1/16", ["1/16", "1/1"], "1/4"]}}}
```

There is one passage and it plays three times. The `grid` has a row for each lane, and in each row a **cell** for each entry of the arrangement, in order. A cell is one of these:

- a chance, such as `"1/2"`, for the whole section
- two chances, which it moves between from the start of the section to its end
- `null`, which leaves the lane as the passage has it.

So the kick is whole, then halved, then whole again, while the rim is nearly silent, fills up, and drops back. In the first bar the rim has one chance in 16 on every pulse, and with this seed none comes up.

`again` stands once for the whole table, and means what it does in [chapter 17](17-repeat-or-redraw.md). <!-- [verified: Conformance.AllCases] The case is grid-as-a-law. -->

When all the sections are the same passage for the same time, write one entry and say how often it plays, with `times`. This came with version 8 of the language: <!-- [verified: Conformance.AllCases] The case is entry-times-grid. -->

<!-- live: one-entry -->
```json
{"schemaVersion": 8,
 "seed": 24,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "rim": {"pulse": "1/16"}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "rim", "pattern": {"residue": [1, [0]]}}}]}},
 "arrangement": [{"passage": "A", "length": "3/4", "times": 8}],
 "grid": {"again": "redraw", "keep": {
   "kick": ["1/1",  "1/1", "1/2", "0/1", "1/2", "1/1", "1/1", "1/1"],
   "rim":  ["1/16", "1/8", "1/4", "1/2", "3/4", "1/2", "1/4", "0/1"]}}}
```

That is eight entries, written once. So there are eight sections, and a row has eight cells. Each section starts the passage afresh, and with `redraw` each has draws of its own. The `length` is the one of [chapter 4](04-passages.md#lengths-that-are-not-bars), for a section that is no whole number of bars.

Planning music on such a table has a history. Xenakis drew one for *Achorripsis* in 1956–57, with a line for each timbre and a column for each unit of time, to show how the sounds are spread over the piece. [Gibson (2023)](../references.md#ref-gibson-2023) prints a transcription of it.
One of the [Xenakis studies](../../examples/xenakis-studies/README.md) has that table as a `grid`, beside a single entry: `{"passage": "field", "length": "13/2", "times": 28}`.

## The whole piece

*Gathering* is written like that. Here is its plan, which is its grid in words:

| Section | Bars | Cello | Wood block | Rim | Kick |
|---|---|---|---|---|---|
| `A` | 8 | gathers | silent | a hit here and there | comes in |
| `B` | 8 | dense | comes in | builds to half | whole |
| `A` | 4 | thin | thin | fills up | silent |
| `B` | 8 | scatters | scatters | scatters | thins to half |

Below the table two sieves do the rest: `field` for the notes of the cello, and `wood` for the rhythm of the block. After four bars of each long section they turn, both at once. The third section is only four bars long, so it ends before its turn would come.

<!-- live: gathering piece gathering -->
```json
{"schemaVersion": 7,
 "title": "Gathering",
 "comment": "Written as densities. A cello in quarter tones, a wood block, a rim and a drum gather, clear, gather again and scatter. After four bars of a long section the sieves under the cello and the block turn, with some of their moduli made others.",
 "seed": 12,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/8",
             "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-16, 24]},
             "lengths": ["1/8", "1/4"],
             "dynamics": ["mf", "f", "p"]},
   "block": {"pulse": "1/16", "dynamics": ["mp", "f"]},
   "rim": {"pulse": "1/16", "dynamics": ["pp", "mp"]},
   "kick": {"pulse": "1/16", "dynamics": ["mf", "p"]}}},
 "patterns": {
   "field": {"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]},
   "wood": {"union": [{"residue": [8, [0, 3]]}, {"residue": [5, [1]]}]},
   "steady": {"fixed": [0, 6, 10], "steps": 16}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"euclid": [8, 8]}, "accent": {"residue": [8, [0]]}}},
     {"law": {"lane": "cello", "pitch": "any", "loop": {"bars": 2}, "again": "repeat", "from": {"ref": "field"},
              "then": [{"at": 4, "from": {"moduli": [{"ref": "field"}, {"8": 7}]}}]}},
     {"length": {"lane": "cello", "where": [{"use": "1/4", "in": {"residue": [8, [0, 5]]}}], "else": "1/8"}},
     {"dynamic": {"lane": "cello", "cycle": ["f", "mf", "p", "mf", "p"]}},
     {"play": {"lane": "block", "pattern": {"ref": "wood"},
               "then": [{"at": 4, "pattern": {"moduli": [{"ref": "wood"}, {"8": 7}]}}]}},
     {"dynamic": {"lane": "block", "where": [{"use": "f", "in": {"meter": "beat"}}], "else": "mp"}},
     {"play": {"lane": "rim", "pattern": {"euclid": [16, 16]}}},
     {"dynamic": {"lane": "rim", "where": [{"use": "mp", "in": {"residue": [8, [4]]}}], "else": "pp"}},
     {"play": {"lane": "kick", "pattern": {"ref": "steady"}, "accent": {"meter": "bar"}}},
     {"dynamic": {"lane": "kick", "cycle": ["mf", "p", "p"]}}]},
   "B": {"statements": [
     {"play": {"lane": "cello", "pattern": {"euclid": [8, 8]}, "accent": {"residue": [8, [0]]}}},
     {"law": {"lane": "cello", "pitch": "any", "loop": {"bars": 2}, "again": "repeat", "like": "A",
              "from": {"moduli": [{"ref": "field"}, {"8": 11, "5": 13}]},
              "then": [{"at": 4, "from": {"moduli": [{"ref": "field"}, {"8": 9, "5": 7}]}}]}},
     {"length": {"lane": "cello", "where": [{"use": "1/4", "in": {"residue": [8, [0, 5]]}}], "else": "1/8"}},
     {"dynamic": {"lane": "cello", "cycle": ["f", "mf", "p", "mf", "p"]}},
     {"play": {"lane": "block", "pattern": {"moduli": [{"ref": "wood"}, {"5": 7}]},
               "then": [{"at": 4, "pattern": {"moduli": [{"ref": "wood"}, {"8": 9, "5": 7}]}}]}},
     {"dynamic": {"lane": "block", "where": [{"use": "f", "in": {"meter": "beat"}}], "else": "mp"}},
     {"play": {"lane": "rim", "pattern": {"euclid": [16, 16]}}},
     {"dynamic": {"lane": "rim", "where": [{"use": "mp", "in": {"residue": [8, [4]]}}], "else": "pp"}},
     {"play": {"lane": "kick", "pattern": {"ref": "steady"}, "accent": {"meter": "bar"}}},
     {"dynamic": {"lane": "kick", "cycle": ["mf", "p", "p"]}}]}},
 "arrangement": [
   {"passage": "A", "bars": 8},
   {"passage": "B", "bars": 8},
   {"passage": "A", "bars": 4},
   {"passage": "B", "bars": 8}],
 "grid": {"again": "redraw", "keep": {
   "cello": [["1/4", "3/4"], "3/4",          "1/3",         ["1/1", "1/8"]],
   "block": ["0/1",          ["1/4", "1/1"], "1/4",         ["1/1", "0/1"]],
   "rim":   ["1/16",         ["1/16", "1/2"], ["1/8", "1/1"], ["3/4", "0/1"]],
   "kick":  [["0/1", "1/1"], "1/1",          "0/1",         ["1/1", "1/2"]]}}}
```

Look for these as it plays:

- **Bar 5.** The cello changes its field. The notes have been getting denser since the beginning, and now they are other notes.
- **Bar 9.** The new section brings a new field. `like` keeps the shape of the cello's line, though the table lets other notes of it through.
- **Bar 17.** The kick is gone, and the cello and the block have thinned out. The rim fills the space in four bars.
- **Bar 21.** All four are there at once, and from here on they go away.

Then change the table, and nothing else. A piece with the same material and another table is another piece.

## Try it

Two sections of four bars, and nothing moves in either. Do two things to it. In the second section, let the kick go from every hit to none, and the rim from one in eight to every hit. And in both sections, let the bass turn after two bars, to a sieve with 7 in place of 5.

<!-- exercise: set-it-moving -->
```json
{"schemaVersion": 7,
 "seed": 5,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}},
   "kick": {"pulse": "1/16"},
   "rim": {"pulse": "1/16"}}},
 "patterns": {
   "one": {"union": [{"residue": [5, [0]]}, {"residue": [4, [1]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "bass", "pitch": "any", "from": {"ref": "one"},
              "again": "repeat"}},
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "rim", "pattern": {"residue": [1, [0]]}}}]}},
 "arrangement": [
   {"passage": "A", "bars": 4},
   {"passage": "A", "bars": 4}],
 "grid": {"again": "redraw", "keep": {
   "kick": ["1/1", "1/1"],
   "rim":  ["1/8", "1/8"]}}}
```

<details>
<summary>Hint</summary>

The first is done in the `grid`, where a cell can hold two chances. The second is one `then` in the law, since both sections play the same passage.

</details>

<details>
<summary>Answer</summary>

<!-- answer: set-it-moving -->
```json
{"schemaVersion": 7,
 "seed": 5,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3",
                      "range": [-12, 24]}},
   "kick": {"pulse": "1/16"},
   "rim": {"pulse": "1/16"}}},
 "patterns": {
   "one": {"union": [{"residue": [5, [0]]}, {"residue": [4, [1]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "bass", "pitch": "any", "from": {"ref": "one"},
              "then": [
                {"at": 2, "from": {"moduli": [{"ref": "one"}, {"5": 7}]}}],
              "again": "repeat"}},
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "rim", "pattern": {"residue": [1, [0]]}}}]}},
 "arrangement": [
   {"passage": "A", "bars": 4},
   {"passage": "A", "bars": 4}],
 "grid": {"again": "redraw", "keep": {
   "kick": ["1/1", ["1/1", "0/1"]],
   "rim":  ["1/8", ["1/8", "1/1"]]}}}
```

The `at` counts from the start of the entry, so the bass turns in bar 3 and again in bar 7. In bar 5 the second section begins, and the first sieve is back.

</details>
