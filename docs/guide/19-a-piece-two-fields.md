---
class: gated
---

# A piece: two fields

**Path: Chance and sieves.** This goes beyond a fixed drum rhythm. For drums alone, go back to [chapter 1](01-a-first-rhythm.md).

This chapter makes a whole piece out of the last three, as [chapter 9](09-a-piece-phasing.md) did for drums: a plan, a section at a time, listening in between. It has one tune, two stocks of notes, and a drum under them.

## The plan

A cello plays a line of four bars. Its notes come from one sieve, and after a while the same line comes from another. Then both come back, shorter.

| Passage | Bars | What happens |
|---|---|---|
| `A` | 8 | The line in the first field, twice |
| `B` | 8 | The same line in the second field, twice |
| `A` | 4 | The first field again, once |
| `B` | 4 | The second again, and the end |

A **field** is only a name here for the notes that a sieve leaves to choose from. The listener is to hear that something has changed at bar 9, and that something has not. So nearly everything stays as it is from one passage to the next.

## The first field

Begin with something that works. This is the bass of [chapter 18](18-a-scale-from-a-sieve.md#draw-from-it), with its rhythm, in another sieve:

<!-- live: in-quarter-tones builds on 18-a-scale-from-a-sieve/drawn -->
```json
{"schemaVersion": 6,
 "seed": 10,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/24 octave", "origin": "C3",
                      "range": [-16, 24]}}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]},
                        {"residue": [5, [1]]}]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "pitch": "any", "from": {"ref": "field_a"},
            "loop": {"bars": 4}}}]}
```

The unit is new as well. A step of a twenty-fourth of an octave is a **quarter tone**, half of the smallest distance on a piano. Many of these notes lie between its keys. A cello can play them, and they give the piece its colour.

The range is small, so that the line stays singable: 16 steps down from C3 and 24 up. In it the sieve has 16 notes.

## A line worth hearing twice

The same five hits in every bar are soon forgotten. A line that has to be known again needs a shape in time. So give it seven notes over two bars, close together in the first and further apart in the second:

<!-- live: the-line -->
```json
{"schemaVersion": 6,
 "seed": 10,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/8",
             "pitch": {"unit": "1/24 octave", "origin": "C3",
                       "range": [-16, 24]}}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]},
                        {"residue": [5, [1]]}]},
   "line": {"fixed": [0, 3, 5, 6, 8, 11, 14], "steps": 16}},
 "statements": [
   {"play": {"lane": "cello", "pattern": {"ref": "line"},
             "accent": {"residue": [16, [0]]}}},
   {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_a"},
            "loop": {"bars": 4}}}]}
```

Only the notes are drawn. The rhythm is fixed, so there is always something to know it by. The draws go round after four bars, which is the rhythm twice.

This is the point to try seeds. Each gives another tune over the same rhythm. This piece has 10.

## Give it breath

All the notes last an eighth, and all are as loud. A player would hold some and let others go:

<!-- live: with-breath -->
```json
{"schemaVersion": 6,
 "seed": 10,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/8",
             "pitch": {"unit": "1/24 octave", "origin": "C3",
                       "range": [-16, 24]},
             "lengths": ["1/4", "1/8", "1/2"],
             "dynamics": ["mf", "p", "f"]}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]},
                        {"residue": [5, [1]]}]},
   "line": {"fixed": [0, 3, 5, 6, 8, 11, 14], "steps": 16}},
 "statements": [
   {"play": {"lane": "cello", "pattern": {"ref": "line"},
             "accent": {"residue": [16, [0]]}}},
   {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_a"},
            "loop": {"bars": 4}}},
   {"length": {"lane": "cello", "where": [
     {"use": "1/2", "in": {"residue": [16, [14]]}},
     {"use": "1/8", "in": {"residue": [16, [5]]}}], "else": "1/4"}},
   {"dynamic": {"lane": "cello",
                "cycle": ["f", "mf", "p", "mf", "f", "mf", "p"]}}]}
```

The last note of the two bars is held for half a bar, and one note in the middle is short. Everything else has a beat.

There are seven marks in the `cycle`, and seven notes in the two bars. So each note of the rhythm always has the same mark, whatever its pitch is.

## The ground

The drum is there to keep time and to be forgotten. It does not change from beginning to end, and it is soft:

<!-- live: the-ground -->
```json
{"schemaVersion": 6,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16", "dynamics": ["mf", "p"]},
   "rim": {"pulse": "1/16", "dynamics": ["pp", "mp"]}}},
 "patterns": {
   "steady": {"fixed": [0, 6, 10], "steps": 16},
   "ticks": {"euclid": [7, 16]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "steady"},
             "accent": {"meter": "bar"}}},
   {"dynamic": {"lane": "kick", "cycle": ["mf", "p", "p"]}},
   {"play": {"lane": "rim", "pattern": {"ref": "ticks"}}},
   {"dynamic": {"lane": "rim", "where": [
     {"use": "mp", "in": {"residue": [8, [4]]}}], "else": "pp"}}]}
```

A drum may have dynamics as a cello does. The kick is only as loud as the middle of the cello line, and the rim is hardly there. In the grid a softer hit of a drum is a lower mark.

## The second field

Now the idea of the piece. Both passages have the same statements, but for the name of the sieve and for `like`:

<!-- live: both-fields -->
```json
{"schemaVersion": 6,
 "seed": 10,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/8",
             "pitch": {"unit": "1/24 octave", "origin": "C3",
                       "range": [-16, 24]}}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]},
                        {"residue": [5, [1]]}]},
   "field_b": {"union": [{"residue": [11, [0, 3, 4]]},
                        {"residue": [13, [1, 6]]}]},
   "line": {"fixed": [0, 3, 5, 6, 8, 11, 14], "steps": 16}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"ref": "line"}}},
     {"law": {"lane": "cello", "pitch": "any",
              "from": {"ref": "field_a"}, "again": "repeat"}}]},
   "B": {"statements": [
     {"play": {"lane": "cello", "pattern": {"ref": "line"}}},
     {"law": {"lane": "cello", "pitch": "any",
              "from": {"ref": "field_b"}, "again": "repeat",
              "like": "A"}}]}},
 "arrangement": [
   {"passage": "A", "bars": 2},
   {"passage": "B", "bars": 2}]}
```

The line begins with two notes on step 1, in both, and rises to its highest note at the end of the second bar, in both. Between those the notes shift under it. The second field has 14 notes in the range where the first had 16, which is near enough for `like` to work.

If you compare with the section before, you will find that A has another tune than the one you heard there. A law in a passage draws under that passage's name, so moving it into one changes its draws. Choose the seed when the passages are in place, and not
before.

## The whole piece

Put the parts together, and count the bars of the plan:

<!-- live: two-fields piece two-fields -->
```json
{"schemaVersion": 6,
 "title": "Two fields",
 "comment": "One cello line in quarter tones over a drum: eight bars in one scale and then eight in another, and both again, shorter. `like` makes it the same line.",
 "seed": 10,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/8",
             "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-16, 24]},
             "lengths": ["1/4", "1/8", "1/2"],
             "dynamics": ["mf", "p", "f"]},
   "kick": {"pulse": "1/16", "dynamics": ["mf", "p"]},
   "rim": {"pulse": "1/16", "dynamics": ["pp", "mp"]}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]},
   "field_b": {"union": [{"residue": [11, [0, 3, 4]]}, {"residue": [13, [1, 6]]}]},
   "line": {"fixed": [0, 3, 5, 6, 8, 11, 14], "steps": 16},
   "ends": {"residue": [16, [14]]},
   "steady": {"fixed": [0, 6, 10], "steps": 16},
   "ticks": {"euclid": [7, 16]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"ref": "line"}, "accent": {"residue": [16, [0]]}}},
     {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_a"}, "loop": {"bars": 4}, "again": "repeat"}},
     {"length": {"lane": "cello", "where": [{"use": "1/2", "in": {"ref": "ends"}}, {"use": "1/8", "in": {"residue": [16, [5]]}}], "else": "1/4"}},
     {"dynamic": {"lane": "cello", "cycle": ["f", "mf", "p", "mf", "f", "mf", "p"]}},
     {"play": {"lane": "kick", "pattern": {"ref": "steady"}, "accent": {"meter": "bar"}}},
     {"dynamic": {"lane": "kick", "cycle": ["mf", "p", "p"]}},
     {"play": {"lane": "rim", "pattern": {"ref": "ticks"}}},
     {"dynamic": {"lane": "rim", "where": [{"use": "mp", "in": {"residue": [8, [4]]}}], "else": "pp"}}]},
   "B": {"statements": [
     {"play": {"lane": "cello", "pattern": {"ref": "line"}, "accent": {"residue": [16, [0]]}}},
     {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_b"}, "loop": {"bars": 4}, "again": "repeat", "like": "A"}},
     {"length": {"lane": "cello", "where": [{"use": "1/2", "in": {"ref": "ends"}}, {"use": "1/8", "in": {"residue": [16, [5]]}}], "else": "1/4"}},
     {"dynamic": {"lane": "cello", "cycle": ["f", "mf", "p", "mf", "f", "mf", "p"]}},
     {"play": {"lane": "kick", "pattern": {"ref": "steady"}, "accent": {"meter": "bar"}}},
     {"dynamic": {"lane": "kick", "cycle": ["mf", "p", "p"]}},
     {"play": {"lane": "rim", "pattern": {"ref": "ticks"}}},
     {"dynamic": {"lane": "rim", "where": [{"use": "mp", "in": {"residue": [8, [4]]}}], "else": "pp"}}]}},
 "arrangement": [
   {"passage": "A", "bars": 8},
   {"passage": "B", "bars": 8},
   {"passage": "A", "bars": 4},
   {"passage": "B", "bars": 4}]}
```

The two passages are long to read because they say nearly everything twice. When only one thing changes, that is a good thing to have in front of you: put the two side by side, and the `from` and the `like` are all that differs.

Play it from bar 5 to bar 12. The line ends its second round, and begins its third in the other field.

## Try it

This is a shorter version, and it stops in the second field, as if it had left the door open. Bring it home: add two bars at the end in which the cello plays alone, in the first field, the line that it began with.

<!-- exercise: bring-it-home -->
```json
{"schemaVersion": 6,
 "seed": 10,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/8",
             "pitch": {"unit": "1/24 octave", "origin": "C3",
                       "range": [-16, 24]}},
   "kick": {"pulse": "1/16"}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]},
                        {"residue": [5, [1]]}]},
   "field_b": {"union": [{"residue": [11, [0, 3, 4]]},
                        {"residue": [13, [1, 6]]}]},
   "line": {"fixed": [0, 3, 5, 6, 8, 11, 14], "steps": 16},
   "steady": {"fixed": [0, 6, 10], "steps": 16}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"ref": "line"}}},
     {"law": {"lane": "cello", "pitch": "any",
              "from": {"ref": "field_a"}, "again": "repeat"}},
     {"play": {"lane": "kick", "pattern": {"ref": "steady"}}}]},
   "B": {"statements": [
     {"play": {"lane": "cello", "pattern": {"ref": "line"}}},
     {"law": {"lane": "cello", "pitch": "any",
              "from": {"ref": "field_b"}, "again": "repeat",
              "like": "A"}},
     {"play": {"lane": "kick", "pattern": {"ref": "steady"}}}]}},
 "arrangement": [
   {"passage": "A", "bars": 4},
   {"passage": "B", "bars": 4}]}
```

<details>
<summary>Hint</summary>

The kick has to be silent, so it needs a passage of its own. In a passage with another name the draws are others, unless you say whose they are.

</details>

<details>
<summary>Answer</summary>

<!-- answer: bring-it-home -->
```json
{"schemaVersion": 6,
 "seed": 10,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/8",
             "pitch": {"unit": "1/24 octave", "origin": "C3",
                       "range": [-16, 24]}},
   "kick": {"pulse": "1/16"}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]},
                        {"residue": [5, [1]]}]},
   "field_b": {"union": [{"residue": [11, [0, 3, 4]]},
                        {"residue": [13, [1, 6]]}]},
   "line": {"fixed": [0, 3, 5, 6, 8, 11, 14], "steps": 16},
   "steady": {"fixed": [0, 6, 10], "steps": 16}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"ref": "line"}}},
     {"law": {"lane": "cello", "pitch": "any",
              "from": {"ref": "field_a"}, "again": "repeat"}},
     {"play": {"lane": "kick", "pattern": {"ref": "steady"}}}]},
   "B": {"statements": [
     {"play": {"lane": "cello", "pattern": {"ref": "line"}}},
     {"law": {"lane": "cello", "pitch": "any",
              "from": {"ref": "field_b"}, "again": "repeat",
              "like": "A"}},
     {"play": {"lane": "kick", "pattern": {"ref": "steady"}}}]},
   "home": {"statements": [
     {"play": {"lane": "cello", "pattern": {"ref": "line"}}},
     {"law": {"lane": "cello", "pitch": "any",
              "from": {"ref": "field_a"}, "again": "repeat",
              "like": "A"}}]}},
 "arrangement": [
   {"passage": "A", "bars": 4},
   {"passage": "B", "bars": 4},
   {"passage": "home", "bars": 2}]}
```

Without `"like": "A"` the notes would come from the right field, and would be another tune.

</details>
