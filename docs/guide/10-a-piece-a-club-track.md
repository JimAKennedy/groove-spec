---
class: gated
---

# A piece: a club track

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

This chapter makes a whole piece, 64 bars long, the way you would make one of your own: a plan, a section at a time, listening in between. It needs what chapters 1 to 7 teach, and not the other two pieces.

## The plan

A track to dance to repeats itself. What keeps it alive is when things come, when they go, and the bar where the floor drops out. So the plan is mostly about that:

| Section | Bars | What happens |
|---|---|---|
| `intro` | 8 | The kick, and a hat that comes in |
| `groove` | 16 | The whole beat, and a conga that answers it |
| `build` | 8 | A snare roll grows, and then the kick stops |
| `drop` | 16 | Everything at once |
| `breakdown` | 8 | The kick is gone |
| `out` | 8 | The beat again, taken apart |

Every section is 8 or 16 bars, so a dancer always knows where the next change will come. The piece can then play with that.

## The beat

Start in the middle, with the section that everything else is more or less of. A kick on every beat, a clap on beats 2 and 4, a hat on every sixteenth, and an open hat between the kicks:

<!-- live: four-on-the-floor tempo 126 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "open_hat": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"residue": [8, [4]]},
   "offbeat": {"residue": [4, [2]]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "clap", "pattern": {"ref": "backbeat"},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]},
             "accent": [{"ref": "offbeat"}, {"meter": "beat"}]}},
   {"play": {"lane": "open_hat", "pattern": {"ref": "offbeat"}}}]}
```

It says little, and it is meant to. The accents do the work. The hat is strongest between the beats, on `offbeat`, and a little weaker on the beat, so it pulls against the kick. The same name serves the open hat, which plays only there.

Names pay off here. `four`, `backbeat` and `offbeat` come back in most sections, and if you want another backbeat, you change it once.

## The groove

Sixteen bars of that are too many without a change. Two are enough:

<!-- live: the-groove tempo 126 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "open_hat": {"pulse": "1/16"},
   "conga": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"residue": [8, [4]]},
   "offbeat": {"residue": [4, [2]]},
   "answer": {"rotate": [{"euclid": [5, 16]}, 2]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "clap", "pattern": {"ref": "backbeat"},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]},
             "accent": [{"ref": "offbeat"}, {"meter": "beat"}]}},
   {"play": {"lane": "open_hat", "pattern": {"ref": "offbeat"}}},
   {"play": {"lane": "conga", "pattern": {"ref": "answer"},
             "accent": {"residue": [16, [2]]}}},
   {"process": {"type": "construction", "lane": "conga",
                "span": [4, 9]}},
   {"process": {"type": "break", "lanes": ["kick", "open_hat"],
                "every": {"bars": 8}, "length": {"bars": 1}}}]}
```

- A conga answers the kick. It is five hits as even as sixteen pulses allow, turned by two so that it leaves beat 1 to the kick. It is silent for five bars, and then has one hit more in each, from bar 6 to bar 10.
- In every eighth bar the kick and the open hat stop. The clap, the hat and the conga go on, so the beat is still there, and its floor is not. When the kick comes back, you notice it for the first time in a while.

Play it from bar 7 to hear that, and then mute the conga to hear what it adds.

## The intro

The start has the same things and fewer of them. There is no clap and no open hat. The hat plays half as often, and comes in from bar 2 on:

<!-- live: intro tempo 126 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "offbeat": {"residue": [4, [2]]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]},
             "accent": {"ref": "offbeat"}}},
   {"process": {"type": "construction", "lane": "hat",
                "span": [0, 7]}}]}
```

The hat has all of its eight hits in bar 8, and the groove follows. It is easier to write an intro after the section that it leads to, because then you know what to leave out.

## The build, and a mistake

Before the loudest section comes the one that makes people wait for it. A snare on every sixteenth, building up over six bars, over the kick and the clap. In the last bar both of these stop, and the roll is alone. "Every pulse" has a short form, so write it so:

<!-- live: a-roll-that-waits tempo 126 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"residue": [8, [4]]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "clap", "pattern": {"ref": "backbeat"}}},
   {"play": {"lane": "snare", "pattern": {"residue": [1, [0]]},
             "accent": [{"meter": "half"}, {"meter": "beat"}]}},
   {"process": {"type": "construction", "lane": "snare",
                "span": [0, 6]}},
   {"process": {"type": "break", "lanes": ["kick", "clap"],
                "every": {"bars": 8}, "length": {"bars": 1}}}]}
```

It is a good spec, and nothing in it is refused. But go to bar 5. The snare is silent there, and in every bar until 7, where the whole roll comes at once.

A `construction` counts the hits of the pattern *as you wrote it*. <!-- [verified: Conformance.AllCases] The case is construction-counts-the-pattern-as-written. --> `{"residue": [1, [0]]}` is a pattern of one pulse with one hit in it, which goes round sixteen
times in a bar. So there is one hit to bring in, and it comes when the span is over. Write the same rhythm as sixteen hits, and there are sixteen:

<!-- live: build tempo 126 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"residue": [8, [4]]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "clap", "pattern": {"ref": "backbeat"}}},
   {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]},
             "accent": [{"meter": "half"}, {"meter": "beat"}]}},
   {"process": {"type": "construction", "lane": "snare",
                "span": [0, 6]}},
   {"process": {"type": "break", "lanes": ["kick", "clap"],
                "every": {"bars": 8}, "length": {"bars": 1}}}]}
```

Now there are two or three more in each bar, from bar 2 to bar 7. The snare's accents are a list, with the half bars strongest and the other beats weaker, so that the roll keeps the beat for you when the kick has stopped.

If something should grow and does not, count the hits in its pattern before you look anywhere else.

## The drop

Then everything comes at once, and a level louder than before:

<!-- live: drop tempo 126 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "open_hat": {"pulse": "1/16"},
   "conga": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"},
   "crash": {"pulse": "1/4"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"residue": [8, [4]]},
   "offbeat": {"residue": [4, [2]]},
   "clave": {"cells": [3, 3, 4, 2, 4]},
   "answer": {"rotate": [{"euclid": [5, 16]}, 2]}},
 "statements": [
   {"play": {"lane": "crash", "pattern": {"fixed": [0], "steps": 32},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "kick", "pattern": {"ref": "four"},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "clap",
             "pattern": {"union": [{"ref": "backbeat"}, {"fixed": [31], "steps": 32}]},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]},
             "accent": [{"ref": "offbeat"}, {"meter": "beat"}]}},
   {"play": {"lane": "open_hat", "pattern": {"ref": "offbeat"},
             "accent": {"ref": "offbeat"}}},
   {"play": {"lane": "conga", "pattern": {"ref": "answer"},
             "accent": {"residue": [16, [2]]}}},
   {"play": {"lane": "toms", "pattern": {"ref": "clave"},
             "accent": {"meter": "bar"}}},
   {"process": {"type": "break", "lanes": ["kick", "clap", "open_hat"],
                "every": {"bars": 8}, "length": {"bars": 1}}}]}
```

- The kick is accented on every beat, and not only at the start of the bar. The open hat has an accent too.
- The toms play the clave of chapter 2, under everything.
- A crash marks the start, and comes back every eight bars. It counts in quarter notes, which is all that it needs, and its pattern is 32 of them long.
- The clap has one more hit in every second bar, on the last sixteenth. `union` adds it to `backbeat`, and leaves the name as it was.
- The eighth bar empties again, and this time the clap goes as well.

The changes stay small on purpose. After the build, sixteen bars that go straight on are what people came for.

## The breakdown

Take the kick away and the track floats. What is left is the conga and the toms, and then only the conga, while a hat comes in to say that the beat is on its way:

<!-- live: breakdown tempo 126 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "hat": {"pulse": "1/16"},
   "conga": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "patterns": {
   "clave": {"cells": [3, 3, 4, 2, 4]},
   "answer": {"rotate": [{"euclid": [5, 16]}, 2]}},
 "statements": [
   {"play": {"lane": "conga", "pattern": {"ref": "answer"},
             "accent": {"residue": [16, [2]]}}},
   {"play": {"lane": "toms", "pattern": {"ref": "clave"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}},
   {"process": {"type": "reduction", "lane": "toms", "span": [2, 7]}},
   {"process": {"type": "construction", "lane": "hat",
                "span": [3, 8]}}]}
```

The toms go hit by hit, the last one first, and are gone in bar 8. The hat is timed to be unfinished: the section ends after 8 bars, with six of its eight hits in place.

## The whole piece

The last section, `out`, is much like the intro backwards. It opens with one more crash. The clap stays for three bars, and the hat loses one hit after each. All that is left to do is to give each section a name and a number of bars:

<!-- live: club tempo 126 piece club -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16", "stratum": "low"},
   "clap": {"pulse": "1/16", "stratum": "mid"},
   "snare": {"pulse": "1/16", "stratum": "mid"},
   "hat": {"pulse": "1/16", "stratum": "high"},
   "open_hat": {"pulse": "1/16", "stratum": "high"},
   "conga": {"pulse": "1/16", "stratum": "mid"},
   "toms": {"pulse": "1/16", "stratum": "low"},
   "crash": {"pulse": "1/4", "stratum": "high"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"residue": [8, [4]]},
   "offbeat": {"residue": [4, [2]]},
   "clave": {"cells": [3, 3, 4, 2, 4]},
   "answer": {"rotate": [{"euclid": [5, 16]}, 2]}},
 "passages": {
   "intro": {"statements": [
     {"play": {"lane": "kick", "pattern": {"ref": "four"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}, "accent": {"ref": "offbeat"}}},
     {"process": {"type": "construction", "lane": "hat", "span": [0, 7]}}]},
   "groove": {"statements": [
     {"play": {"lane": "kick", "pattern": {"ref": "four"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "clap", "pattern": {"ref": "backbeat"}, "accent": {"meter": "beat"}}},
     {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]},
               "accent": [{"ref": "offbeat"}, {"meter": "beat"}]}},
     {"play": {"lane": "open_hat", "pattern": {"ref": "offbeat"}}},
     {"play": {"lane": "conga", "pattern": {"ref": "answer"}, "accent": {"residue": [16, [2, 9]]}}},
     {"process": {"type": "construction", "lane": "conga", "span": [4, 9]}},
     {"process": {"type": "break", "lanes": ["kick", "open_hat"], "every": {"bars": 8},
                  "length": {"bars": 1}}}]},
   "build": {"statements": [
     {"play": {"lane": "kick", "pattern": {"ref": "four"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "clap", "pattern": {"ref": "backbeat"}}},
     {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]},
               "accent": [{"meter": "half"}, {"meter": "beat"}]}},
     {"process": {"type": "construction", "lane": "snare", "span": [0, 6]}},
     {"process": {"type": "break", "lanes": ["kick", "clap"], "every": {"bars": 8},
                  "length": {"bars": 1}}}]},
   "drop": {"statements": [
     {"play": {"lane": "crash", "pattern": {"fixed": [0], "steps": 32}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "kick", "pattern": {"ref": "four"}, "accent": {"meter": "beat"}}},
     {"play": {"lane": "clap", "pattern": {"union": [{"ref": "backbeat"}, {"fixed": [31], "steps": 32}]},
               "accent": {"meter": "beat"}}},
     {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]},
               "accent": [{"ref": "offbeat"}, {"meter": "beat"}]}},
     {"play": {"lane": "open_hat", "pattern": {"ref": "offbeat"}, "accent": {"ref": "offbeat"}}},
     {"play": {"lane": "conga", "pattern": {"ref": "answer"}, "accent": {"residue": [16, [2, 9]]}}},
     {"play": {"lane": "toms", "pattern": {"ref": "clave"}, "accent": {"meter": "bar"}}},
     {"process": {"type": "break", "lanes": ["kick", "clap", "open_hat"], "every": {"bars": 8},
                  "length": {"bars": 1}}}]},
   "breakdown": {"statements": [
     {"play": {"lane": "conga", "pattern": {"ref": "answer"}, "accent": {"residue": [16, [2, 9]]}}},
     {"play": {"lane": "toms", "pattern": {"ref": "clave"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}},
     {"process": {"type": "reduction", "lane": "toms", "span": [2, 7]}},
     {"process": {"type": "construction", "lane": "hat", "span": [3, 8]}}]},
   "out": {"statements": [
     {"play": {"lane": "crash", "pattern": {"fixed": [0], "steps": 32}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "kick", "pattern": {"ref": "four"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "clap", "pattern": {"ref": "backbeat"}}},
     {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}, "accent": {"ref": "offbeat"}}},
     {"process": {"type": "reduction", "lane": "clap", "span": [2, 4]}},
     {"process": {"type": "reduction", "lane": "hat", "span": [0, 8]}}]}},
 "arrangement": [
   {"passage": "intro", "bars": 8},
   {"passage": "groove", "bars": 16},
   {"passage": "build", "bars": 8},
   {"passage": "drop", "bars": 16},
   {"passage": "breakdown", "bars": 8},
   {"passage": "out", "bars": 8}]}
```

It lasts about two minutes. Play it from the start once. Then go to bar 24, the last of the groove, and listen as far as bar 34: the kick is out, comes back, goes out again, and the drop lands.

Two things in it are not in the sections above:

- A lane may say its `stratum`, which is `"low"`, `"mid"` or `"high"`. It changes no hit. It helps an engine that has no drum of that name to choose one.
- The conga's accent names pulse 9 as well as 2. The conga has no hit there, so it does nothing. An accent never adds a hit.

It is [`examples/pieces/club.json`](../../examples/pieces/club.json), if you would like it as a file.

## Try it

The silence before the drop is one bar long. Make it two: in the last **two** bars of these eight, the kick and the clap stop, and only the snare goes on.

<!-- exercise: two-bars-of-nothing tempo 126 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"residue": [8, [4]]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "clap", "pattern": {"ref": "backbeat"}}},
   {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]},
             "accent": [{"meter": "half"}, {"meter": "beat"}]}},
   {"process": {"type": "construction", "lane": "snare",
                "span": [0, 6]}},
   {"process": {"type": "break", "lanes": ["kick", "clap"],
                "every": {"bars": 8}, "length": {"bars": 1}}}]}
```

<details>
<summary>Hint</summary>

A break is the last part of its cycle, and `length` says how much of it.

</details>

<details>
<summary>Answer</summary>

<!-- answer: two-bars-of-nothing tempo 126 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"residue": [8, [4]]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "clap", "pattern": {"ref": "backbeat"}}},
   {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]},
             "accent": [{"meter": "half"}, {"meter": "beat"}]}},
   {"process": {"type": "construction", "lane": "snare",
                "span": [0, 6]}},
   {"process": {"type": "break", "lanes": ["kick", "clap"],
                "every": {"bars": 8}, "length": {"bars": 2}}}]}
```

The cycle is still eight bars, and the roll still builds until bar 7. Now it arrives with nothing under it. Which is better? That depends on the floor, so play both.

</details>
